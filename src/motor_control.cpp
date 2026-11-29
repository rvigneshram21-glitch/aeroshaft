#include "motor_control.h"

MotorState motor={};

static void (*logFn)(const char*)=nullptr;
static uint32_t lastServiceMs=0;
static bool     dirPending=false;      // direction change waits until duty reaches 0

static void say(const char* fmt, ...){
  if(!logFn) return;
  char b[120]; va_list ap; va_start(ap,fmt); vsnprintf(b,sizeof b,fmt,ap); va_end(ap);
  logFn(b);
}

void motorSetLogger(void (*fn)(const char*)){ logFn=fn; }

static void writeDuty(float pct){
  motor.dutyPct=pct;
  if(!motor.pwmOk) return;
  uint32_t maxv=(1u<<MOTOR_PWM_BITS)-1;
  ledcWrite(MOTOR_ENA_PIN,(uint32_t)lroundf(pct/100.0f*maxv));
}

static void applyDirection(){
  // IN1/IN2 are only changed while the duty is 0 (no shoot-through, no hard reversal)
  digitalWrite(MOTOR_IN1_PIN,motor.reverse?LOW:HIGH);
  digitalWrite(MOTOR_IN2_PIN,motor.reverse?HIGH:LOW);
}
static void coast(){ digitalWrite(MOTOR_IN1_PIN,LOW); digitalWrite(MOTOR_IN2_PIN,LOW); }

float motorDutyForSpeed(uint8_t s){
  if(!s) return 0;
  // 1-100 % speed -> MIN..MAX duty, so every non-zero set-point actually turns the motor
  return MOTOR_MIN_DUTY+(MOTOR_MAX_DUTY-MOTOR_MIN_DUTY)*(s/100.0f);
}

void motorBegin(){
  // Safe state before anything else runs: driver disabled, both inputs low.
  pinMode(MOTOR_ENA_PIN,OUTPUT); digitalWrite(MOTOR_ENA_PIN,LOW);
  pinMode(MOTOR_IN1_PIN,OUTPUT); pinMode(MOTOR_IN2_PIN,OUTPUT); coast();
  motor={};
  motor.lastSource="boot";
  motor.pwmOk=ledcAttach(MOTOR_ENA_PIN,MOTOR_PWM_HZ,MOTOR_PWM_BITS);
  writeDuty(0);
  lastServiceMs=millis();
}

void motorCommand(int on, int speedPct, int reverse, const char* source){
  bool wasOn=motor.on;
  if(speedPct>=0) motor.speedPct=(uint8_t)constrain(speedPct,0,100);
  if(on>=0) motor.on=on!=0;
  if(reverse>=0&&(bool)reverse!=motor.reverse){
    if(motor.dutyPct>0.5f) dirPending=true;          // ramp down, flip, ramp up
    else { motor.reverse=reverse!=0; if(motor.on) applyDirection(); }
  }
  motor.lastSource=source;
  if(motor.on&&!wasOn){
    motor.onSinceMs=millis(); motor.starts++;
    if(!dirPending) applyDirection();
  }
  motor.targetDuty=(motor.on&&!dirPending)?motorDutyForSpeed(motor.speedPct):0;
  say("Motor %s speed %u%% %s (target duty %.0f%%) by %s",motor.on?"ON":"OFF",motor.speedPct,
      motor.reverse?"REV":"FWD",motor.targetDuty,source);
}

void motorEmergencyStop(const char* source){
  motor.on=false; motor.targetDuty=0; dirPending=false;
  writeDuty(0); coast(); motor.ramping=false;
  motor.lastSource=source;
  say("Motor EMERGENCY STOP by %s",source);
}

void motorService(uint32_t now){
  float dt=(now-lastServiceMs)/1000.0f;
  if(dt<0.01f) return;                                // 100 Hz is plenty for a soft ramp
  lastServiceMs=now;
  if(dt>0.2f) dt=0.2f;                                // after a long loop stall, no jump

  if(motor.on&&MOTOR_MAX_RUN_MS&&now-motor.onSinceMs>MOTOR_MAX_RUN_MS){
    motor.autoStops++;
    say("Motor auto-stop after %lu min (safety timeout)",(unsigned long)(MOTOR_MAX_RUN_MS/60000UL));
    motorCommand(0,-1,-1,"timeout");
  }

  float d=motor.dutyPct, t=motor.targetDuty, step=MOTOR_RAMP_PCT_S*dt;
  // Start from standstill: jump straight to the minimum duty so the motor breaks away
  if(d<0.5f&&t>0) d=min<float>(t,MOTOR_MIN_DUTY);
  else if(d<t) d=min(t,d+step);
  else if(d>t) d=max(t,d-step);
  if(t==0&&d<MOTOR_MIN_DUTY*0.5f) d=0;                // below this it does not turn anyway
  motor.ramping=fabsf(d-t)>0.05f;
  if(fabsf(d-motor.dutyPct)>0.01f) writeDuty(d);

  if(d==0){
    if(dirPending){                                   // stopped: now it is safe to reverse
      dirPending=false; motor.reverse=!motor.reverse;
      if(motor.on){ applyDirection(); motor.targetDuty=motorDutyForSpeed(motor.speedPct); }
    }else if(!motor.on) coast();
  }
}

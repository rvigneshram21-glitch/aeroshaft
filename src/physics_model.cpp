#include "physics_model.h"

PhysicsState phys={};
static Rls2 models[2];                  // [0] vibration vs current, [1] thermal rise vs F
static Rls2 &vibM=models[0], &thM=models[1];
static uint16_t decoupledS=0;

void physicsReset(){
  rlsReset(vibM,0.02f); rlsReset(thM,0.0f);
  phys.heatF=0; phys.vibReady=phys.thermReady=false; decoupledS=0;
}

Rls2* physicsModels(size_t &bytes){ bytes=sizeof(models); return models; }

void physicsUpdate(const PhysicsInputs& in){
  // ---- Load-normalised vibration ----
  if(in.vibOk&&in.curOk){
    if(in.learn) rlsUpdate(vibM,in.amps,in.vibRms);
    phys.vibReady=vibM.n>=120;
    phys.vibPred=rlsPredict(vibM,in.amps);
    if(phys.vibPred<0) phys.vibPred=0;
    phys.vibResid=in.vibRms-phys.vibPred;
    float sd=sqrtf(vibM.residVar); if(sd<0.005f) sd=0.005f;
    phys.vibResidZ=phys.vibReady?phys.vibResid/sd:0;
  }else{ phys.vibReady=false; phys.vibResidZ=0; }

  // ---- I^2 thermal model ----
  float i2=in.curOk?in.amps*in.amps:0;
  phys.heatF+=(i2-phys.heatF)/THERM_TAU_S;
  if(in.motorOk&&in.ambOk&&in.curOk){
    phys.riseC=in.motorC-in.ambientC;
    if(in.learn) rlsUpdate(thM,phys.heatF,phys.riseC,0.9995f);
    phys.thermReady=thM.n>=300&&thM.xMax>0.05f;
    phys.riseExpC=rlsPredict(thM,phys.heatF);
    phys.thermResidC=phys.thermReady?phys.riseC-phys.riseExpC:0;
    // Probe check: the model expects a clear rise but the probe stays at ambient
    bool dec=phys.thermReady&&(phys.riseExpC-thM.t0)>8.0f&&(phys.riseC-thM.t0)<0.25f*(phys.riseExpC-thM.t0);
    decoupledS=dec?min(decoupledS+1,10000):0;
    phys.probeDecoupled=decoupledS>=120;
  }else{
    phys.riseC=(in.motorOk&&in.ambOk)?in.motorC-in.ambientC:NAN;
    phys.thermReady=false; phys.thermResidC=0; phys.probeDecoupled=false; decoupledS=0;
  }
}

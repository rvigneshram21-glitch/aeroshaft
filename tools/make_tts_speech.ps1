# Generates spoken-sentence WAV files with the Windows speech synthesizer, used
# as the "human speech" class when training the sound classifier.
# Usage: powershell -File tools/make_tts_speech.ps1 -Out C:\Users\HP\aeroshaft_datasets\tts
param([string]$Out = "$env:USERPROFILE\aeroshaft_datasets\tts")
Add-Type -AssemblyName System.Speech
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$sentences = @(
 "Good morning, which floor would you like to go to?", "Please hold the door for me, thank you very much.",
 "The meeting starts at ten thirty in the conference room on the fifth floor.", "Did you watch the cricket match last night? It was amazing.",
 "I think the lift is a bit slow today, but it is working fine.", "Can you please press the button for the ground floor?",
 "We need to submit the project report before Friday evening.", "The weather is very hot today, I hope it rains soon.",
 "Excuse me, is this the way to the main reception?", "My phone battery is almost dead, do you have a charger?",
 "Let us go for lunch after this class, the canteen has biryani today.", "Attention please, the building will close at nine p m.",
 "Hello, how are you? I have not seen you for a long time.", "The maintenance team will inspect the elevator on Monday.",
 "Please keep your bags away from the doors while they are closing.", "One, two, three, four, five, six, seven, eight, nine, ten.",
 "I am calling to confirm the appointment for tomorrow afternoon.", "This is a test of the public address system.",
 "Students are requested to assemble in the auditorium at noon.", "Could you turn the music down a little, I am on a call.",
 "The quick brown fox jumps over the lazy dog near the river bank.", "We are going to the fourth floor, the lab is on the left side.",
 "Thank you for waiting, the doors are now opening.", "I forgot my identity card at home, can you let me in?",
 "The results will be announced on the website next week.", "Please do not use the lift in case of fire, use the stairs.",
 "My friend is waiting for me at the entrance of the library.", "It was nice talking to you, see you again tomorrow.",
 "The printer on the third floor is out of paper again.", "Ladies and gentlemen, welcome to the annual technical symposium.",
 "Where did you keep the keys for the server room?", "Our team won the first prize in the hackathon yesterday.",
 "Do you know when the next bus to the city leaves?", "The coffee machine is broken, let us go downstairs.",
 "Can everyone hear me clearly at the back of the hall?", "I will send you the presentation slides by email tonight.",
 "Remember to switch off the lights and fans before leaving.", "Mom called and asked us to come home early today.",
 "The professor said the exam will cover chapters one to five.", "Wait for me, I am coming, please do not close the door.",
 "There is a lot of traffic on the highway this evening.", "Let me check the schedule and get back to you in ten minutes.",
 "Happy birthday to you, happy birthday dear friend.", "Is anybody there? Hello? Can you hear me?",
 "The new building has six floors and two elevators.", "Please speak slowly, I cannot understand what you are saying.",
 "Okay, okay, I understand, we will do it your way.", "Why is it so noisy here today? Is there a function going on?",
 "Please stand clear of the doors, the lift is moving up.", "The canteen will remain closed on Sunday for cleaning.",
 "We should practise the song once more before the concert.", "What time is it now? I think we are already late.",
 "The security guard asked everyone to show their passes.", "I love this song, can you play it again please?",
 "Our flight has been delayed by two hours because of fog.", "Please call the electrician to fix the corridor light.",
 "Hurry up, the lift is here, come in quickly.", "That was a very interesting lecture on machine learning.",
 "Hi, I am new here, could you tell me where the office is?", "The cleaning staff will mop the floor at eight o clock.")
$voices = @("Microsoft David Desktop", "Microsoft Zira Desktop")
$fmt = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(16000, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)
$rng = New-Object System.Random 42
$n = 0
foreach ($v in $voices) {
  $s = New-Object System.Speech.Synthesis.SpeechSynthesizer
  $s.SelectVoice($v)
  for ($i = 0; $i -lt $sentences.Count; $i++) {
    $s.Rate = $rng.Next(-3, 4)
    $file = Join-Path $Out ("speech_{0}_{1:D2}.wav" -f ($v.Split(' ')[1].ToLower()), $i)
    $s.SetOutputToWaveFile($file, $fmt)
    $s.Speak($sentences[$i])
    $s.SetOutputToNull()
    $n++
  }
  $s.Dispose()
}
"$n speech files written to $Out"

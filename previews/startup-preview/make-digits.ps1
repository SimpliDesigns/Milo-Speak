# Generates local test audio only; do not redistribute this clip bank.
param([string]$Voice='Microsoft David Desktop')
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Speech
$s=[System.Speech.Synthesis.SpeechSynthesizer]::new()
$out=[IO.MemoryStream]::new()
try {
 $s.SelectVoice($Voice)
 $s.Rate=2
 $s.Volume=75
 $fmt=[System.Speech.AudioFormat.SpeechAudioFormatInfo]::new(16000,[System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen,[System.Speech.AudioFormat.AudioChannel]::Mono)
 foreach($name in 'zero','one','two','three','four','five','six','seven','eight','nine') {
  $ms=[IO.MemoryStream]::new()
  try {
   $s.SetOutputToAudioStream($ms,$fmt)
   $s.Speak($name)
   $s.SetOutputToNull()
   $b=$ms.ToArray()
   if($b.Length -lt 5000 -or $b.Length -gt 38400 -or $b.Length % 2) { throw "Invalid clip length for $name" }
   $out.Write($b,0,$b.Length)
   $pad=New-Object byte[] (38400-$b.Length)
   $out.Write($pad,0,$pad.Length)
  } finally { $ms.Dispose() }
 }
 [IO.File]::WriteAllBytes((Join-Path $PSScriptRoot 'main/digits.pcm'),$out.ToArray())
} finally { $out.Dispose(); $s.Dispose() }

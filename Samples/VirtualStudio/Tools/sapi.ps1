param([Parameter(Mandatory=$true)][string]$Folder)
$ErrorActionPreference='Stop'
# Only installed Windows desktop voices are used. The text is data, never SSML.
Add-Type -AssemblyName System.Speech
Add-Type -ReferencedAssemblies System.Speech -TypeDefinition @'
using System;
using System.IO;
using System.Collections.Generic;
using System.Speech.Synthesis;
public static class StudioSpeech {
    public static void Generate(string dir) {
        string text = File.ReadAllText(Path.Combine(dir,"line.txt"));
        if (text.Length==0 || text.Length>500) throw new ArgumentException("Line length");
        var events = new List<string>();
        using (SpeechSynthesizer voice = new SpeechSynthesizer()) {
            string lang = System.Text.RegularExpressions.Regex.IsMatch(text,@"[\u3400-\u9fff]") ? "zh" : "en";
            foreach(var v in voice.GetInstalledVoices())
                if(v.Enabled && v.VoiceInfo.Culture.TwoLetterISOLanguageName==lang) {
                    voice.SelectVoice(v.VoiceInfo.Name);
                    break;
                }
            voice.VisemeReached += (s,e) => events.Add(e.AudioPosition.Ticks+","+e.Duration.Ticks+","+e.Viseme);
            // Keep the PCM stream on the same 16 kHz clock as desktop viseme positions.
            var format = new System.Speech.AudioFormat.SpeechAudioFormatInfo(
                16000, System.Speech.AudioFormat.AudioBitsPerSample.Sixteen, System.Speech.AudioFormat.AudioChannel.Mono);
            voice.SetOutputToWaveFile(Path.Combine(dir,"voice.wav"),format);
            voice.Speak(text);
            voice.SetOutputToNull();
        }
        File.WriteAllLines(Path.Combine(dir,"cues.csv"),events);
    }
}
'@
[StudioSpeech]::Generate($Folder)

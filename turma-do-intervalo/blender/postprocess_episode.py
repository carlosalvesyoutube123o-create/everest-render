#!/usr/bin/env python3
"""Create a Brazilian Portuguese guide-voice track and burned-in subtitles."""
import os, subprocess, wave, struct, tempfile

ROOT=os.path.dirname(os.path.abspath(__file__))
VIDEO=os.path.join(ROOT,"turma-do-intervalo-ep01.mp4")
AUDIO=os.path.join(ROOT,"dialogos-ptbr.wav")
SRT=os.path.join(ROOT,"legendas-ptbr.srt")
FINAL=os.path.join(ROOT,"turma-do-intervalo-ep01-final.mp4")
RATE=22050
# One provisional Brazilian Portuguese guide voice. Character-specific studio voices can replace it later.
LINES=[
(0.0,3.2,"Guardem tudo. Hoje tem prova surpresa."),
(3.3,5.8,"Eu devia ter ficado na cama."),
(14.2,16.5,"E aí, estudou pra prova?"),
(16.6,18.2,"Que prova?"),
(18.3,20.8,"Foi mal! O ônibus atrasou!"),
(21.0,23.5,"Você veio a pé."),
(28.2,32.0,"Se eu olhar pra folha com confiança, será que ela responde?"),
(32.2,34.5,"Só se a folha tiver pena de você."),
(43.2,47.0,"Gente, foco. A questão mais importante é: que horas sai a merenda?"),
(47.2,49.0,"Isso vai pro grupo."),
(60.0,62.0,"Calma! A merenda não tem culpa."),
(62.2,64.2,"Você salvou meu recreio."),
(70.0,74.0,"A avaliação de hoje é colaboração. Quero ver vocês ajudando uns aos outros."),
(80.0,82.5,"Talvez hoje não tenha sido tão ruim."),
(85.0,88.0,"E isso foi só segunda-feira..."),
]
def run(args):
    subprocess.run(args,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
def srt_time(t):
    ms=round(t*1000); h,ms=divmod(ms,3600000); m,ms=divmod(ms,60000); s,ms=divmod(ms,1000)
    return f"{h:02}:{m:02}:{s:02},{ms:03}"
# Render each spoken line and place it on a 90-second PCM timeline.
total=int(90*RATE)
mix=[0]*total
subs=[]
with tempfile.TemporaryDirectory() as tmp:
    for i,(start,end,text) in enumerate(LINES,1):
        wav=os.path.join(tmp,f"line-{i:02}.wav")
        run(["espeak-ng","-v","pt-br","-s","154","-p","48","-a","165","-w",wav,text])
        with wave.open(wav,"rb") as wf:
            frames=wf.readframes(wf.getnframes())
            channels=wf.getnchannels(); width=wf.getsampwidth(); rate=wf.getframerate()
        if width!=2 or rate!=RATE:
            converted=os.path.join(tmp,f"line-{i:02}-converted.wav")
            run(["ffmpeg","-y","-i",wav,"-ar",str(RATE),"-ac","1","-sample_fmt","s16",converted])
            with wave.open(converted,"rb") as wf: frames=wf.readframes(wf.getnframes())
        samples=struct.unpack("<"+"h"*(len(frames)//2),frames)
        offset=int(start*RATE)
        for k,v in enumerate(samples):
            p=offset+k
            if p>=total: break
            mix[p]=max(-32768,min(32767,mix[p]+int(v*0.72)))
        subs.append(f"{i}\n{srt_time(start)} --> {srt_time(end)}\n{text}\n")
with wave.open(AUDIO,"wb") as wf:
    wf.setnchannels(1); wf.setsampwidth(2); wf.setframerate(RATE)
    wf.writeframes(struct.pack("<"+"h"*len(mix),*mix))
with open(SRT,"w",encoding="utf-8") as f: f.write("\n".join(subs))
# Burn readable Portuguese subtitles and mux the guide voice into the vertical video.
run(["ffmpeg","-y","-i",VIDEO,"-i",AUDIO,"-vf",
     f"subtitles={SRT}:force_style='FontName=DejaVu Sans,FontSize=18,PrimaryColour=&H00FFFFFF,OutlineColour=&H00101010,BorderStyle=1,Outline=2,Shadow=1,Alignment=2,MarginV=100'",
     "-map","0:v:0","-map","1:a:0","-c:v","libx264","-preset","veryfast","-crf","23",
     "-c:a","aac","-b:a","128k","-shortest",FINAL])
print(FINAL)

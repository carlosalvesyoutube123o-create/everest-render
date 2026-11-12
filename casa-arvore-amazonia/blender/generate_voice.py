#!/usr/bin/env python3
"""Gera voz Kokoro em português e legendas palavra por palavra."""
import os, re, wave, struct, subprocess, tempfile
import numpy as np
import soundfile as sf
from kokoro import KPipeline

ROOT=os.path.dirname(os.path.abspath(__file__))
TEXT=os.path.join(os.path.dirname(ROOT),"narracao.txt")
VIDEO=os.path.join(ROOT,"casa-arvore-amazonia-raw.mp4")
AUDIO=os.path.join(ROOT,"narracao-kokoro.wav")
SRT=os.path.join(ROOT,"legendas-palavra-a-palavra.srt")
FINAL=os.path.join(ROOT,"casa-arvore-amazonia-final.mp4")
RATE=24000
def run(args):
    subprocess.run(args,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
def stamp(t):
    ms=max(0,round(t*1000)); h,ms=divmod(ms,3600000); m,ms=divmod(ms,60000); s,ms=divmod(ms,1000)
    return f"{h:02}:{m:02}:{s:02},{ms:03}"
with open(TEXT,encoding="utf-8") as f: lines=[x.strip() for x in f if x.strip()]
pipeline=KPipeline(lang_code='p')
total=np.zeros(60*RATE,dtype=np.float32)
subs=[]; idx=1
for i,line in enumerate(lines):
    start=i*4.0
    chunks=[]
    for _,_,audio in pipeline(line,voice='pm_alex',speed=1.08):
        chunks.append(np.asarray(audio,dtype=np.float32))
    if not chunks: raise RuntimeError("Kokoro não gerou áudio para: "+line)
    clip=np.concatenate(chunks)
    offset=int(start*RATE); usable=min(len(clip),int(3.85*RATE),len(total)-offset)
    if usable>0: total[offset:offset+usable]=clip[:usable]
    words=re.findall(r"\S+",line)
    # sincronização proporcional à duração real da fala; uma palavra por legenda
    duration=usable/RATE
    weights=[max(1,len(re.sub(r"[^\wáéíóúâêôãõç]", "",w,flags=re.I))) for w in words]
    denom=sum(weights); cursor=start
    for word,w in zip(words,weights):
        end=cursor+duration*w/denom
        subs.append(f"{idx}\n{stamp(cursor)} --> {stamp(end)}\n{word}\n")
        idx+=1; cursor=end
with wave.open(AUDIO,"wb") as wf:
    wf.setnchannels(1); wf.setsampwidth(2); wf.setframerate(RATE)
    wf.writeframes((np.clip(total,-1,1)*32767).astype("<i2").tobytes())
with open(SRT,"w",encoding="utf-8") as f:f.write("\n".join(subs))
run(["ffmpeg","-y","-i",VIDEO,"-i",AUDIO,"-vf",
     f"scale=1080:1920:flags=lanczos,subtitles={SRT}:force_style='FontName=DejaVu Sans,FontSize=22,Bold=1,PrimaryColour=&H00FFFFFF,OutlineColour=&H00101010,BorderStyle=1,Outline=3,Shadow=1,Alignment=2,MarginV=170'",
     "-map","0:v:0","-map","1:a:0","-c:v","libx264","-preset","veryfast","-crf","20",
     "-r","30","-c:a","aac","-b:a","160k","-t","60","-movflags","+faststart",FINAL])
print("Vídeo final:",FINAL)

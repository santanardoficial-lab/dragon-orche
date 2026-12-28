# Descarga un subconjunto de VSCO 2 Community Edition (CC0) y lo renombra a midi_vel_rr.wav
import os, re, shutil, subprocess, time, urllib.parse, urllib.request
from concurrent.futures import ThreadPoolExecutor
REPO='https://github.com/sgossner/VSCO-2-CE.git'; REV='52ceb8232052f43e60090dbdccc6eff7d0252ac2'
RAW=f'https://raw.githubusercontent.com/sgossner/VSCO-2-CE/{REV}/'
S,B,W='Strings/','Brass/','Woodwinds/'
MAP={ # instrumento: {articulacion: carpeta}   cor=corta, tre=tremolo, piz=pizzicato
 'Violines':{'sus':S+'Violin Section/susVib','cor':S+'Violin Section/Spic','tre':S+'Violin Section/Trem','piz':S+'Violin Section/Pizz'},
 'ViolinSolo':{'sus':S+'Solo Violin/Arco Vib','cor':S+'Solo Violin/spic','tre':S+'Solo Violin/Trem','piz':S+'Solo Violin/Pizz'},
 'Violas':{'sus':S+'Viola Section/susvib','cor':S+'Viola Section/spic','tre':S+'Viola Section/trem','piz':S+'Viola Section/pizz'},
 'Cellos':{'sus':S+'Cello Section/susvib','cor':S+'Cello Section/spic','tre':S+'Cello Section/trem','piz':S+'Cello Section/pizzT'},
 'Contrabajo':{'sus':S+'Solo Contrabass/SusVib','cor':S+'Solo Contrabass/Spic','tre':S+'Solo Contrabass/Trem','piz':S+'Solo Contrabass/Pizz'},
 'Trompeta':{'sus':B+'Trumpet/sus','cor':B+'Trumpet/stac'},'Trompa':{'sus':B+'F Horn/sus','cor':B+'F Horn/stac'},
 'Trombon':{'sus':B+'Tenor Trombone/sus','cor':B+'Tenor Trombone/stac'},'Tuba':{'sus':B+'Tuba/sus','cor':B+'Tuba/stac'},
 'Flauta':{'sus':W+'Flute/susvib','cor':W+'Flute/stac'},'Piccolo':{'sus':W+'Piccolo/Sus','cor':W+'Piccolo/Stac'},
 'Oboe':{'sus':W+'Oboe/Sus','cor':W+'Oboe/Stacc'},'Clarinete':{'sus':W+'Clarinet/susLong','cor':W+'Clarinet/stac'},
 'Fagot':{'sus':W+'Bassoon/sus','cor':W+'Bassoon/stac'}}
P='VSCO 1 Percussion/'
PERC=['Percussion/Timpani/Timpani1_Hit',P+'drums/bass/',P+'drums/snare/drum1/',P+'varMetal/Cymbals/clash/',P+'varMetal/Gong/',P+'drums/other/ethnic/giant/mallet/']
def git(*a): return subprocess.check_output(['git','-C','vsco',*a])
if not os.path.isdir('vsco'):
    subprocess.check_call(['git','clone','--filter=blob:none','--no-checkout',REPO,'vsco'])
files=git('ls-tree','-r','--name-only',REV).decode().split('\n')
N=dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11); picks=[]
for inst,arts in MAP.items():
    for art,folder in arts.items():
        g={}
        for f in sorted(files):
            if os.path.dirname(f)!=folder or not f.endswith('.wav'): continue
            name=os.path.basename(f); m=re.search(r'_([A-G])(#?)(\d)',name)
            if not m: continue
            off=0 if folder.endswith('Arco Vib') else 12   # convencion de octava verificada por afinacion
            note=12*(int(m[3])+1)+N[m[1]]+len(m[2])+off
            v=re.search(r'_v(\d)|_(p|mf|f)(?=[_.])',name)
            vel=int(v[1]) if v and v[1] else {'p':1,'mf':2,'f':3}.get(v[2] if v else 'p',1)
            g.setdefault(note,{}).setdefault(vel,[]).append(f)
        for note,vs in g.items():
            for i,vel in enumerate(sorted({min(vs),max(vs)})):
                for rr,f in enumerate(vs[vel][:2]): picks.append((f,f'Samples/{inst}/{art}/{note}_{i+1}_{rr+1}.wav'))
key=36
for prefix in PERC:                                   # percusion: un golpe por tecla
    hits=[f for f in files if f.startswith(prefix) and f.endswith('.wav') and not re.search('click|sfx|roll|rim',f,re.I)]
    for f in hits[::max(1,len(hits)//6)][:6]:
        picks.append((f,f'Samples/Percusion/sus/{key}_1_1.wav')); key+=1
def download(src,dst):                               # descarga directa, con reintentos
    if os.path.exists(dst) and os.path.getsize(dst)>0: return
    url=RAW+urllib.parse.quote(src)
    os.makedirs(os.path.dirname(dst),exist_ok=True)
    for attempt in range(5):
        try:
            with urllib.request.urlopen(url,timeout=90) as r, open(dst+'.part','wb') as out: shutil.copyfileobj(r,out)
            os.replace(dst+'.part',dst); return
        except Exception as e:
            if attempt==4: raise RuntimeError(f'No se pudo descargar {src}: {e}')
            time.sleep(5*(attempt+1))
with ThreadPoolExecutor(8) as pool: list(pool.map(lambda p: download(*p),picks))
download('LICENSE','Samples/LICENSE_VSCO2.txt')
print(len(picks),'muestras listas en ./Samples')

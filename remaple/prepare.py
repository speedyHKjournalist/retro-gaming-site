"""Stage a matched ReMaple release. Run from the site root."""
import hashlib, json, shutil, argparse, subprocess
from pathlib import Path

parser=argparse.ArgumentParser()
parser.add_argument('--web',type=Path,default=Path.home()/'Downloads/ReMaple-web/web')
parser.add_argument('--wz',type=Path,default=Path.home()/'Downloads/wz_files')
parser.add_argument('--image',type=Path,default=Path('linux/alpine-x86-64-Cosmic-public-v2.img'))
parser.add_argument('--pack',action='store_true')
parser.add_argument('--seed',type=Path,help='Local admin-only state.bin from an isolated seed builder')
args=parser.parse_args()
out=Path('remaple/client')
out.mkdir(exist_ok=True)
local=Path('remaple/local')
web=args.web
def replace(s,a,b):
    if s.count(a)!=1: raise ValueError('Unsupported release at '+a)
    return s.replace(a,b)

for name in ('gpu.mjs','input.mjs','audio.js','startup.mjs','index.json','v083-startup.js'):
    shutil.copyfile(web/name,out/name)
tiles=replace((web/'tiles.mjs').read_text(),
    'fn edge(a:vec2f,b:vec2f)->f32 {return a.x*b.y-b.x*a.y;}',
    Path('remaple/edge.wgsl').read_text().rstrip())
(out/'tiles.mjs').write_text(tiles)
glue=hashlib.sha256((out/'v083-startup.js').read_bytes()).hexdigest()
def digest(path):
    with path.open('rb') as src:
        return hashlib.file_digest(src,'sha256').hexdigest()

wasm=web/'v083-startup.wasm'
with wasm.open('rb') as src:
    frames=''.join(hashlib.sha256(block).hexdigest() for block in iter(lambda:src.read(4<<20),b''))
build=dict(glue=glue,wasm=digest(wasm),wasmFrames=hashlib.sha256(frames.encode()).hexdigest())
(out/'build.json').write_text(json.dumps(build))
page=(web/'page.js').read_text().split('async function start(){')[0]
page=replace(page,'async function run() {','export async function run({port,compiled,context,signal,metrics,frame}) {')
page=replace(page,'new URLSearchParams(location.search)','new URLSearchParams("online")')
page=replace(page,'new AudioContext({sampleRate:48000})','context')
page=replace(page,"'/audio.js'","new URL('./audio.js',import.meta.url)")
page=replace(page,"new Worker('/worker.js')","new Worker(new URL('./worker.js',import.meta.url))")
page=replace(page,'worker.onerror=e=>','signal.addEventListener("abort",()=>reject(Error("Stopped")),{once:true})\n                worker.onerror=e=>')
page=replace(page,"files:[...document.querySelector('#files').files],auto,online})","files:[],auto,online,port,compiled,metrics},[port])")
page=replace(page,'if(!auto) await audio.resume()',"""if(!auto){
            audio.resume()
            const wake=()=>audio.resume()
            if(audio.state!=='running')document.addEventListener('pointerdown',wake,{once:true,signal})
        }""")
page=replace(page,'frames++','frames++;frame()')
page=replace(page,'button.disabled=false','button.disabled=true')
page=page.replace('WSS endpoint','TCP endpoint')
page=replace(page,"document.querySelector('#diagnose').checked","false")
page=replace(page,"if(frames===1 || lit===1)", "if(lit===1)canvas.dispatchEvent(new Event('playing'))\n                            if(frames===1 || lit===1)")
page=replace(page,"status.textContent+=line+'\\n'","status.textContent=(status.textContent+line+'\\n').slice(-16000)")
(out/'page.js').write_text(page)
worker=(web/'worker.js').read_text()
worker=replace(worker,"await (await fetch('/endpoints.json')).json()", """[8484,7575,7576,7577].map((port,i)=>({host:'192.168.86.100',port,route:i?'channel/'+i:'login'}))""")
worker=replace(worker,"(await import('/network.mjs')).transport(endpoints)","(await import('../network.js')).transport(data.port,data.metrics)")
worker=replace(worker,'({transport,inputs:',"""({transport,instantiateWasm(imports,receive){
                const instance=new WebAssembly.Instance(data.compiled,imports)
                receive(instance,data.compiled)
                return instance.exports
            },inputs:""")
worker=replace(worker,"location.origin+'/v083-startup.js'","new URL('./v083-startup.js',location.href).href")
(out/'worker.js').write_text(worker.replace("'/","'./").replace("'./client/MapleStory.exe'","'/client/MapleStory.exe'"))
(out/'resources.mjs').write_text(replace((web/'resources.mjs').read_text(),"fetch('/index.json')","fetch(new URL('./index.json',import.meta.url))"))
target=out/'v083-startup.wasm'
if not target.exists() or digest(target)!=build['wasm']:
    shutil.copyfile(wasm,target)
if not args.pack:
    raise SystemExit

def pack(path,relative):
    target=local/relative
    target.parent.mkdir(exist_ok=True,parents=True)
    digest=hashlib.sha256()
    chunks=[]
    with path.open('rb') as source, target.open('wb') as dest:
        while raw:=source.read(4<<20):
            digest.update(raw)
            data=subprocess.run(['zstd','-q','-6','-c'],input=raw,stdout=subprocess.PIPE,check=True).stdout if relative.endswith('.zst') else raw
            chunks.append([len(data),len(raw),hashlib.sha256(raw).hexdigest()])
            dest.write(data)
    print(relative,target.stat().st_size,flush=True)
    return dict(path=relative,bytes=path.stat().st_size,packed=target.stat().st_size,sha256=digest.hexdigest(),chunks=chunks)
names=[n for n in json.loads((out/'index.json').read_text())['files'] if n.endswith('.wz')]
if len(names)!=17:raise ValueError('Expected 17 WZ')
manifest=dict(version=1,image=pack(args.image,'server/v1/alpine-x86-64-Cosmic.img.zst'),
    wasm=pack(web/'v083-startup.wasm','client/v1/v083-startup.wasm.zst'),
    glue=pack(web/'v083-startup.js','client/v1/v083-startup.js'),
    wz={name:pack(args.wz/name,'wz/v083/'+name+'.zst') for name in names})
if args.seed:
    with args.seed.open('rb') as src:
        meta=json.loads(src.read(4096))
        def blocks_digest(length):
            pieces=[]
            while length:
                data=src.read(min(4<<20,length))
                if not data:raise ValueError('Truncated seed')
                pieces.append(hashlib.sha256(data).hexdigest())
                length-=len(data)
            return hashlib.sha256(''.join(pieces).encode()).hexdigest()
        base=hashlib.sha256(''.join(c[2] for c in manifest['image']['chunks']).encode()).hexdigest()
        if meta['version']!=1 or not meta['seed'] or meta['baseId']!=base or \
           blocks_digest(meta['overlaySize'])!=meta['overlayHash'] or \
           blocks_digest(meta['size'])!=meta['stateHash'] or src.read(1):
            raise ValueError('Seed does not match the base image or its own metadata')
    manifest['seed']=pack(args.seed,'server/v1/state.bin.zst')
staging=local/'manifest.tmp'
staging.write_text(json.dumps(manifest,indent=2))
staging.replace(local/'manifest.json')

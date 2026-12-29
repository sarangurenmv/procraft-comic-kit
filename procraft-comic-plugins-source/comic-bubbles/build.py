import json,hashlib,zipfile
def sl(k,label,lo,hi,start,names=None,unit=None):
    c={"key":k,"type":"slider","label":label,"least":lo,"most":hi,"step":1,"starts":start}
    if names:c["names"]=names
    if unit:c["unit"]=unit
    return c
def sw(k,label,on):return {"key":k,"type":"switch","label":label,"starts":on}
controls=[sl("mode","My finger does",0,2,0,["Stamp / Select","Move handles","Delete"]),
 sl("type","I'm editing",0,3,0,["Normal","Cloud","Shout","Whisper"]),
 sl("round","Roundness",0,100,75),sl("spike","Spikiness",0,100,50),sl("thick","Line thickness",1,30,6,unit=" px"),
 sw("tail","Tail",True),sw("crook","Crooked tail",False),
 sl("colour","Border color",0,2,0,["Black","White","Brush"]),sl("fill","Fill color",0,2,0,["White","Black","Brush"]),
 sl("apply","Apply counter",0,999,0),sw("mid","Middle curve handle",False),sl("convert","Change type counter",0,999,0),sw("fuse","Fuse overlapping bubbles",False),sl("tails","Number of tails",1,4,1)]
wasm=open("plugin.wasm","rb").read()
m={"schema":1,"id":"animator.comic-bubbles","name":"Comic bubbles","version":"1.3.0","holds":["hooks"],"publisher":{"name":"Made with Claude"},
 "description":"Speech, thought, shout and whisper bubbles with tails you can drag.",
 "compat":{"procraft":{"interface":12}},"permissions":["artwork.read","panel"],"hooks":[],
 "layer_kinds":[{"key":"bubbles","label":"Add speech bubble stamp","badge":{"lines":[{"points":[0.12,0.2,0.88,0.2,0.88,0.65,0.48,0.65,0.25,0.88,0.3,0.65,0.12,0.65,0.12,0.2]}]}}],
 "actions":[{"key":"tools","label":"Comic bubble tools","place":"layers"}],"controls":controls,
 "files":[{"path":"plugin.wasm","sha256":hashlib.sha256(wasm).hexdigest(),"size":len(wasm)}]}
with zipfile.ZipFile("comic-bubbles.procraft-plugin","w",8) as z:
    z.writestr("craft-extension.json",json.dumps(m));z.writestr("plugin.wasm",wasm)

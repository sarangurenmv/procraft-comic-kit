import json,hashlib,zipfile
def sl(k,label,lo,hi,start,names=None,unit=None):
    c={"key":k,"type":"slider","label":label,"least":lo,"most":hi,"step":1,"starts":start}
    if names:c["names"]=names
    if unit:c["unit"]=unit
    return c
controls=[sl("mode","My finger does",0,2,0,["Cut / Select","Move points","Delete"]),
 sl("side","Horizontal space",0,300,48,unit=" px"),sl("top","Vertical space",0,300,67,unit=" px"),
 sl("thick","Frame thickness",1,40,5,unit=" px"),sl("gaph","Gap side by side",0,120,20,unit=" px"),sl("gapv","Gap stacked",0,120,40,unit=" px"),
 sl("colour","Border color",0,5,0,["Black","Brush","White","Grey","Red","Blue"]),sl("fill","Panel fill",0,3,0,["None","White","Black","Brush"]),
 sl("gutter","Outside the panels",0,1,0,["See-through","White"]),{"key":"snap","type":"switch","label":"Snap nearly straight cuts","starts":True}]
wasm=open("plugin.wasm","rb").read()
m={"schema":1,"id":"animator.comic-panels","name":"Comic panels","version":"1.1.0","holds":["hooks"],"publisher":{"name":"Made with Claude"},
 "description":"A comic frame layer: drag to cut panels, move their points, set borders and gaps.",
 "compat":{"procraft":{"interface":12}},"permissions":["artwork.read","panel"],"hooks":[],
 "layer_kinds":[{"key":"panels","label":"Add comic panels","badge":{"lines":[{"points":[0.15,0.15,0.85,0.15,0.85,0.85,0.15,0.85,0.15,0.15]},{"points":[0.15,0.45,0.85,0.6]}]}}],
 "actions":[{"key":"tools","label":"Comic panel tools","place":"layers"}],"controls":controls,
 "files":[{"path":"plugin.wasm","sha256":hashlib.sha256(wasm).hexdigest(),"size":len(wasm)}]}
with zipfile.ZipFile("comic-panels.procraft-plugin","w",8) as z:
    z.writestr("craft-extension.json",json.dumps(m));z.writestr("plugin.wasm",wasm)

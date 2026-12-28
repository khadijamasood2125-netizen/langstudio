const http=require('http'),fs=require('fs'),path=require('path'),{spawnSync}=require('child_process'),{DatabaseSync}=require('node:sqlite');
const db=new DatabaseSync(path.join(__dirname,'langstudio.db'));
db.exec('CREATE TABLE IF NOT EXISTS projects(name TEXT PRIMARY KEY, data TEXT)');
const engine=path.join(__dirname,process.platform==='win32'?'engine.exe':'engine');
const send=(res,code,body,type='application/json')=>{res.writeHead(code,{'Content-Type':type+'; charset=utf-8'});res.end(type==='application/json'?JSON.stringify(body):body)};
http.createServer((req,res)=>{
  let raw='';
  req.on('data',d=>{raw+=d;if(raw.length>30000)req.destroy()});
  req.on('end',async()=>{try{
    if(req.method==='GET'&&req.url==='/')return send(res,200,fs.readFileSync(path.join(__dirname,'public/index.html')),'text/html');
    if(req.method==='GET'&&req.url==='/api/projects')return send(res,200,db.prepare('SELECT name,data FROM projects ORDER BY name').all());
    if(req.method!=='POST'||!(req.headers['content-type']||'').startsWith('application/json'))return send(res,404,{fail:'Not found'});
    const b=JSON.parse(raw),kw=b.kw;
    if(!Array.isArray(kw)||kw.length!==11||new Set([...kw,'true','false']).size!==13||!kw.every(k=>/^[A-Za-z_]\w{0,29}$/.test(k)))
      return send(res,400,{fail:'Keywords must be 11 different words, not true or false (letters, digits, _)'});
    if(req.url==='/api/delete'){db.prepare('DELETE FROM projects WHERE name=?').run(String(b.name));return send(res,200,{ok:true})}
    if(req.url==='/api/grammar'||req.url==='/api/web'){const w=req.url==='/api/web',o=spawnSync(engine,[kw.join(','),w?'web':'grammar'],{input:String(b.code||''),timeout:3000,encoding:'utf8'});
      if(o.status!==0)return send(res,500,{fail:'Compile engine.c again'});return send(res,200,w?{html:o.stdout}:JSON.parse(o.stdout))}
    if(req.url==='/api/ai'){const key=process.env.ANTHROPIC_API_KEY;if(!key)return send(res,200,{fail:'AI is off. Set ANTHROPIC_API_KEY and restart the server.'});
      const a=await fetch('https://api.anthropic.com/v1/messages',{method:'POST',signal:AbortSignal.timeout(30000),headers:{'content-type':'application/json','x-api-key':key,'anthropic-version':'2023-06-01'},
        body:JSON.stringify({model:'claude-haiku-5-5',max_tokens:700,system:'You tutor beginners in LANGSTUDIO. No semicolons; blocks use braces. Keywords in order (int, print, if, else, while, float, string, bool, and, or, not): '+kw.join(', ')+'. Answer briefly, in plain text, in the language of the question.',
          messages:[{role:'user',content:'Question: '+String(b.q).slice(0,500)+'\nCompiler error: '+String(b.error).slice(0,300)+'\nCode:\n'+String(b.code).slice(0,8000)}]})});
      const j=await a.json();return send(res,200,a.ok?{text:j.content.filter(c=>c.type==='text').map(c=>c.text).join('')}:{fail:'AI request failed: '+(j.error?.message||a.status)})}
    if(req.url==='/api/save'){db.prepare('INSERT OR REPLACE INTO projects VALUES(?,?)').run(String(b.name).slice(0,40),JSON.stringify({kw,code:String(b.code),web:String(b.web||'')}));return send(res,200,{ok:true})}
    const r=spawnSync(engine,[kw.join(',')],{input:String(b.code),timeout:3000,maxBuffer:4e6,encoding:'utf8'});
    if(r.status!==0)return send(res,500,{fail:'Engine did not run. Compile it first (see README).'});
    send(res,200,JSON.parse(r.stdout));
  }catch(e){send(res,500,{fail:e.message})}});
}).listen(3000,'127.0.0.1',()=>console.log('LANGSTUDIO: http://localhost:3000'));

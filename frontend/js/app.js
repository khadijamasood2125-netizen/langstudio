const bps=new Set;
const $=s=>document.querySelector(s),$$=s=>[...document.querySelectorAll(s)],esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const ROLES=['Whole number','Print','If','Else','While loop','Decimal','Text','True/false','AND','OR','NOT'],STD='int,print,if,else,while,float,string,bool,and,or,not'.split(',');
let langs={Standard:STD,Nova:'whole,show,check,otherwise,repeat,decimal,words,flag,and,or,not'.split(',')},files={},cur='',res=null,ptab='Output',stage=0;
const toast=m=>{const t=$('#toast');t.textContent=m;t.className='on';setTimeout(()=>t.className='',2200)};
const api=(u,kw,name='',code='',web='')=>fetch(u,{method:'POST',headers:{'X-LS':'1'},body:[kw.join(),name,code,web].map(x=>x.replace(/[\x1e\x1f]/g,'')).join('\x1f')});
const sample=k=>`${k[0]} total = 0\n${k[0]} i = 1\n${k[4]} i <= 5 {\n    total = total + i\n    i = i + 1\n}\n${k[2]} total > 10 {\n    ${k[1]} "Big total"\n} ${k[3]} {\n    ${k[1]} "Small total"\n}\n${k[1]} total`;
const RULES={declare:'{type} {name} = {value}',assign:'{name} = {value}',print:'show {value}',if:'check {cond} {',else:'} otherwise {',loop:'repeat {cond} {',end:'}',title:'page {value}',heading:'heading {value}',text:'text {value}',button:'button {value}',input:'input {value}'};
const PRESETS={'Braces':RULES,'Roman Urdu':{declare:'rakho {name} = {value} bataur {type}',assign:'ab {name} = {value}',print:'dikhao {value}',if:'agar {cond} to',else:'warna',loop:'jabtak {cond} karo',end:'khatam',title:'naam {value}',heading:'surkhi {value}',text:'likho {value}',button:'button_banao {value}',input:'khana {value}'},
'Sentences':{declare:'let {name} be {value} as {type};',assign:'set {name} to {value};',print:'say({value});',if:'when ({cond}) begin',else:'otherwise',loop:'as long as ({cond}) begin',end:'end',title:'app called {value}',heading:'big {value}',text:'write {value}',button:'tap {value}',input:'ask {value}'}};
const syn={Nova:RULES};
const fill=(t,m)=>t.replace(/\{(type|name|value|cond)\}/g,(a,x)=>m[x]);
function code(k,T){if(!T)return sample(k);const f=(r,m={})=>fill(T[r],m),d=(n,v)=>f('declare',{type:k[0],name:n,value:v}),say=v=>'    '+f('print',{value:v});
return[d('total',0),d('i',1),f('loop',{cond:'i <= 5'}),'    '+f('assign',{name:'total',value:'total + i'}),'    '+f('assign',{name:'i',value:'i + 1'}),f('end'),f('if',{cond:'total > 10'}),say('"Big total"'),f('else'),say('"Small total"'),f('end'),f('print',{value:'total'})].join('\n')}
const header=n=>syn[n]?'@syntax\n'+Object.entries(syn[n]).map(x=>x.join('=')).join('\n')+'\n@end\n':'';
const pages={home:'Home',create:'Languages',editor:'Editor',lab:'Compiler lab',concepts:'Concepts'};
const NI={home:'M3 11l9-8 9 8M5 10v10h5v-6h4v6h5V10',create:'M12 3l2.5 5.5L20 11l-5.500 2.500L12 19l-2.500-5.500L4 11l5.500-2.500z',editor:'M8 7l-5 5 5 5M16 7l5 5-5 5M14 4l-4 16',lab:'M9 3h6M10 3v6l-5 10a1 1 0 001 2h12a1 1 0 001-2L14 9V3M8 15h8',concepts:'M12 7a2 2 0 100-4 2 2 0 000 4M6 21a2 2 0 100-4 2 2 0 000 4M18 21a2 2 0 100-4 2 2 0 000 4M11 7l-4 10M13 7l4 10',web:'M12 3a9 9 0 100 18 9 9 0 000-18M3 12h18M12 3c5 5 5 13 0 18M12 3c-5 5-5 13 0 18'};
const svgi=d=>`<svg viewBox="0 0 24 24"><path d="${d}"/></svg>`;
$('#nav').innerHTML=`<div class="brand">${$('#splash .mark').outerHTML.replace(/lg/g,'lg2')}<span>LANG<b>STUDIO</b></span></div>`+Object.entries(pages).map(([k,v])=>`<button data-go="${k}" title="${v}"><i>${svgi(NI[k])}</i><span>${v}</span></button>`).join('')+`<button id="fold" title="Open or close panel"><i>${svgi('M15 5l-7 7 7 7')}</i><span>Collapse</span></button>`;
$('#fold').onclick=()=>document.body.classList.toggle('mini');
function go(p){$$('.page').forEach(s=>s.classList.toggle('act',s.id==p));$$('#nav button').forEach(b=>b.className=b.dataset.go==p?'on':'');if(p=='lab')lab()}
document.addEventListener('click',e=>{const d=e.target.closest('[data-go],[data-file],[data-p],[data-s],[data-use]')?.dataset;if(!d)return;
if(d.go)go(d.go);if(d.file)openFile(d.file);if(d.p){ptab=d.p;panel()}if(d.s){stage=+d.s;lab()}if(d.use){newFile(prompt('File name','main.lang'),d.use)}});
$('#enter').onclick=()=>$('#splash').classList.add('off');
const ICON={create:'M8 40l4-12L34 6l8 8-22 22zM28 12l8 8',editor:'M16 14L6 24l10 10M32 14l10 10-10 10M28 8l-8 32',web:'M6 10h36v28H6zM6 18h36M12 25h14M12 31h22'};
$('#cards').innerHTML=[['create','Create a language','Choose your own words and write your own syntax rules.'],['editor','Write and run','Files, folders, tabs, error help and full screen.'],['editor','Run and convert','Open websites in the browser. Convert code to C, Python or JavaScript.']].map(c=>`<div class="card" data-go="${c[0]}"><svg viewBox="0 0 48 48"><path d="${ICON[c[0]]}"/></svg><b>${c[1]}</b><p>${c[2]}</p></div>`).join('');
/* languages */
$('#words').innerHTML=ROLES.map((r,i)=>`<label>${r}<input class="w" value="${STD[i]}"></label>`).join('');
const words=()=>$$('.w').map(i=>i.value.trim()),valid=k=>k.every(x=>/^[A-Za-z_]\w{0,29}$/.test(x))&&new Set([...k,'true','false']).size==13;
$('#words').insertAdjacentHTML('afterend','<h3>Write your own syntax</h3><p>Keep {type}, {name}, {value} and {cond} where those parts go. Change everything else as you like.</p><select id="preset" aria-label="Start from a style"></select><div class="grid" id="syn"></div>');
$('#preset').innerHTML=Object.keys(PRESETS).map(n=>`<option>${n}</option>`).join('');
$('#syn').innerHTML=Object.keys(RULES).map(r=>`<label>${r}<input class="r" data-r="${r}" style="width:100%"></label>`).join('');
const rules=()=>Object.fromEntries($$('.r').map(i=>[i.dataset.r,i.value.trim()]));
const preview=()=>{const T=rules();$('#prev').textContent=code(words(),T)+'\n\n// Web page commands\n'+['title','heading','text','button','input'].map(r=>fill(T[r],{value:'"Hello"'})).join('\n')};
const load=T=>{$$('.r').forEach(i=>i.value=T[i.dataset.r]);preview()};$('#preset').onchange=e=>load(PRESETS[e.target.value]);$('#words').oninput=$('#syn').oninput=preview;load(RULES);
const badRules=T=>{const need={declare:['type','name','value'],assign:['name','value'],print:['value'],if:['cond'],loop:['cond'],title:['value'],heading:['value'],text:['value'],button:['value'],input:['value']};for(const r in RULES){if(!T[r])return r+' is empty';for(const x of need[r]||[])if(!T[r].includes('{'+x+'}'))return r+' needs {'+x+'}'}return new Set(Object.values(T)).size<12?'Two rules are the same':''};
function library(){$('#lib').innerHTML=Object.entries(langs).map(([n,k])=>`<div class="card"><b>${esc(n)}</b><p>${esc(syn[n]?syn[n].if+' | '+syn[n].print:'Standard syntax')}</p><button data-use="${esc(n)}">New file in this language</button></div>`).join('');$('#lang').innerHTML=Object.keys(langs).map(n=>`<option>${esc(n)}</option>`).join('');if(files[cur])$('#lang').value=files[cur].lang;const w=$('#wlang'),v=w.value;w.innerHTML=$('#lang').innerHTML;if(langs[v])w.value=v}
$('#lsave').onclick=async()=>{const n=$('#lname').value.trim(),k=words();if(!/^[\w ]{1,30}$/.test(n)||n=='Standard')return toast('Give your language a new name (letters and numbers)');if(!valid(k))return toast('All 11 words must be different names');const T=rules(),bad=badRules(T);if(bad)return toast(bad);langs[n]=k;syn[n]=T;await api('/api/save',k,'lang:'+n,JSON.stringify(T));library();toast(n+' added to your library')};
/* files */
const src=$('#src');
function tree(){const g={};Object.keys(files).sort().forEach(p=>{const[d,f]=p.includes('/')?p.split('/'):['',p];(g[d]=g[d]||[]).push([p,f])});
$('#tree').innerHTML=Object.entries(g).map(([d,l])=>(d?`<div>▾ 📁 ${esc(d)}</div>`:'')+l.map(([p,f])=>`<div data-file="${esc(p)}" class="${d?'f ':''}${p==cur?'on':''}">📄 ${esc(f)}</div>`).join('')).join('');
$('#tabs').innerHTML=Object.keys(files).filter(p=>files[p].open).map(p=>`<button data-file="${esc(p)}" class="${p==cur?'on':''}">${esc(p)}</button>`).join('')}
function openFile(p){cur=p;files[p].open=true;src.value=files[p].code;$('#lang').value=files[p].lang;res=null;tree();paint();panel()}
const kw=()=>langs[files[cur]?.lang]||STD;
async function store(){const f=files[cur];if(!f)return;const r=await(await api('/api/save',kw(),cur,f.code,f.lang)).json();if(!r.ok)throw 0}
function newFile(n,lang='Standard',folder=''){n=(n||'').trim();if(!n)return;if(!/^[\w.-]{1,30}$/.test(n))return toast('Use letters, numbers, dot, dash');const p=folder?folder+'/'+n:n;if(files[p])return toast('That file already exists');files[p]={lang,code:starter(p,lang)??code(langs[lang],syn[lang])};go('editor');openFile(p);store().catch(()=>toast('Server is not running'))}
$('#nf').onclick=()=>{const d=cur.includes('/')?cur.split('/')[0]:'';newFile(prompt('New file name'+(d?' in '+d:''),'file.lang'),$('#lang').value,d)};
$('#nd').onclick=()=>{const d=(prompt('Folder name')||'').trim();if(/^[\w-]{1,30}$/.test(d))newFile('main.lang',$('#lang').value,d);else if(d)toast('Use letters, numbers, dash')};
$('#del').onclick=async()=>{if(!cur||!confirm('Delete '+cur+'?'))return;await api('/api/delete',kw(),cur);delete files[cur];cur='';const n=Object.keys(files)[0];n?openFile(n):(src.value='',tree(),paint())};
$('#save').onclick=()=>store().then(()=>toast('Saved')).catch(()=>toast('Could not save'));
$('#lang').onchange=e=>{if(files[cur]){files[cur].lang=e.target.value;paint();store().catch(()=>{})}};
$('#full').onclick=()=>document.fullscreenElement?document.exitFullscreen():$('#ide').requestFullscreen();
function paint(){const k=['for','to','input','func','return',...kw(),...(Object.values(syn[files[cur]?.lang]||{}).join(' ').replace(/\{\w+\}/g,'').match(/[A-Za-z_]\w*/g)||[])];$('#hl').innerHTML=src.value.split(/("[^"\n]*"|\b\w+\b)/).map((t,i)=>i%2?`<span class="${t[0]=='"'?'s':k.includes(t)?'k':/^\d/.test(t)?'n':''}">${esc(t)}</span>`:esc(t)).join('')+'\n';$('#nums').innerHTML=src.value.split('\n').map((_,i)=>`<span data-n="${i+1}" class="${bps.has(cur+':'+(i+1))?'bp':''}">${i+1}</span>`).join('\n');status()}
function status(){const a=src.value.slice(0,src.selectionStart).split('\n');$('#status').textContent=`${cur||'No file'}  |  Line ${a.length}, Col ${a.at(-1).length+1}  |  ${files[cur]?.lang||''}`}
src.oninput=()=>{if(files[cur])files[cur].code=src.value;paint()};src.onclick=src.onkeyup=status;
src.onscroll=()=>{$('#hl').scrollTop=$('#nums').scrollTop=src.scrollTop;$('#hl').scrollLeft=src.scrollLeft};
src.onkeydown=e=>{const put=t=>{e.preventDefault();src.setRangeText(t,src.selectionStart,src.selectionEnd,'end');src.oninput()};
if((e.ctrlKey||e.metaKey)&&e.key=='Enter'){e.preventDefault();run()}else if((e.ctrlKey||e.metaKey)&&e.key=='s'){e.preventDefault();$('#save').click()}
else if(e.key=='Tab'&&!e.shiftKey)put('    ');else if(e.key=='Enter'){const l=src.value.slice(0,src.selectionStart).split('\n').pop();put('\n'+l.match(/^ */)[0]+(l.trim().endsWith('{')?'    ':''))}};
/* run */
async function run(){if(!files[cur])return toast('Create a file first');$('#out').textContent='Compiling…';try{await store();res=await(await api('/api/run',kw(),cur,'@input '+$('#stdin').value.replace(/\n/g,' ')+'\n'+header(files[cur].lang)+src.value)).json();ptab=res.error?'Problems':'Output';panel()}catch{$('#out').textContent='Compiler did not answer. Start the server with start.bat.'}}
$('#run').onclick=run;
const near=(a,b)=>{let r=[...Array(b.length+1).keys()];for(let i=1;i<=a.length;i++){let d=r[0];r[0]=i;for(let j=1;j<=b.length;j++){const t=r[j];r[j]=Math.min(t+1,r[j-1]+1,d+(a[i-1]!=b[j-1]));d=t}}return r[b.length]};
function suggest(){const e=res?.error;if(!e)return'';const k=kw(),line=src.value.split('\n')[e.line-1]||'';for(const w of line.replace(/"[^"]*"/g,'').match(/[A-Za-z_]\w+/g)||[]){const c=k.find(x=>x!=w&&near(w,x)==1);if(c&&!k.includes(w))return`Did you mean “${c}” instead of “${w}”?`}return e.hint}
function panel(){$('#ptabs').innerHTML=['Output','Problems','Tokens','TAC','Optimized'].map(n=>`<button data-p="${n}" class="${n==ptab?'on':''}">${n}</button>`).join('');const o=$('#out'),e=res?.error;if(!res){o.textContent='Press Run or Ctrl+Enter.';return}
o.textContent=ptab=='Output'?(res.output.join('\n')||(e?'Fix the problem first.':'Finished with no output.')):ptab=='Problems'?(e?`✖ ${e.phase} error, line ${e.line}\n${e.msg}\n💡 ${suggest()}`:'✔ No errors.')+(res.warnings?'\n⚠ Unused variables: '+res.warnings:''):ptab=='Tokens'?res.tokens.map(t=>t.join('   ')).join('\n'):res[ptab=='TAC'?'tac':'opt'].join('\n')}
/* lab */
const INFO=[['Lexical analysis','The lexer reads characters and groups them into tokens.'],['Syntax analysis','A recursive descent parser checks tokens against the grammar.'],['Semantic analysis','Names and data types are checked with a symbol table.'],['Intermediate code','The program becomes Three-Address Code: one operation per line.'],['Optimization','Constant folding and dead code elimination. Crossed lines were removed or rewritten.'],['Output','The optimized code is executed.']];
function lab(){$('#stages').innerHTML=INFO.map((x,i)=>`<button data-s="${i}" class="${i==stage?'go':''}">${i+1}. ${x[0]}</button>`).join('');$('#explain').textContent=INFO[stage][1];if(!res){$('#stage').textContent='Nothing to show yet. Run a file first.';return}
const chip=(t,s='',c='')=>[t,s,c],e=res.error,ok=e?`${e.phase} error on line ${e.line}: ${e.msg}`:'Passed';
const list=[res.tokens.map(t=>chip(t[2],t[1])),[...res.tokens.filter(t=>t[1]=='KEYWORD').map(t=>chip(t[2]+' statement','line '+t[0])),chip(e?.phase=='Syntax'?ok:'Grammar passed')],[chip(e?.phase=='Semantic'?ok:e?'Not reached or earlier error':'Types are correct')],res.tac.map(t=>chip(t)),[...res.tac.filter(t=>!res.opt.includes(t)).map(t=>chip(t,'before','gone')),...res.opt.map(t=>chip(t,'after'))],res.output.map(t=>chip(t))][stage];
$('#stage').innerHTML=list.slice(0,150).map((x,i)=>`<div class="chip ${x[2]}" style="animation-delay:${Math.min(i*.05,2)}s">${esc(x[0])}<small>${esc(x[1])}</small></div>`).join('')||'Nothing at this stage.'}
$('#gbtn').onclick=async()=>{try{const g=await(await api('/api/grammar',kw())).json();$('#gram').innerHTML=`<p>${g.ll1?'The grammar is LL(1).':'LL(1) conflict.'}</p><table><tr><th>Symbol<th>FIRST<th>FOLLOW</tr>${g.sets.map(s=>`<tr><td>${s[0]}<td>${esc(s[1].join(' ')+(s[2]?' ε':''))}<td>${esc(s[3].join(' '))}`).join('')}</table>`}catch{toast('Server is not running')}};
$('#web h2').insertAdjacentHTML('afterend','<label>Language for this page <select id="wlang"></select></label>');
document.addEventListener('change',e=>{if(e.target.id!='wlang')return;const T=syn[e.target.value]||RULES;$('#wc').value=[['title','My App'],['heading','Welcome'],['text','Made in my own language'],['input','Your name'],['button','Start']].map(([r,v])=>fill(T[r],{value:`"${v}"`})).join('\n')});
$('#gen').onclick=async()=>{const h=await(await api('/api/web',langs[$('#wlang').value]||STD,'',header($('#wlang').value)+$('#wc').value)).text(),m=h.match(/ERR (.*)/);$('#werr').textContent=m?m[1]:'Built.';if(!m)$('#pv').srcdoc=h};
/* chatbot: a small Naive Bayes intent classifier trained in the browser */
const DATA={loop:'loop while repeat again iterate loop kaise likhun',cond:'if else condition check compare agar condition',vars:'variable declare number text decimal type value variable banana',error:'error fix wrong problem bug not working masla theek',lang:'create own language keyword library zaban banana',opt:'optimize optimization faster constant folding dead code',hello:'hello hi salam hey'};
const tok=s=>s.toLowerCase().match(/[a-z]+/g)||[],vocab=new Set(Object.values(DATA).flatMap(tok));
function intent(q){const w=tok(q).filter(x=>vocab.has(x));if(!w.length)return'';return Object.entries(DATA).map(([k,d])=>{const t=tok(d);return[k,w.reduce((s,x)=>s+Math.log((t.filter(y=>y==x).length+1)/(t.length+vocab.size)),0)]}).sort((a,b)=>b[1]-a[1])[0][0]}
function answer(q){const k=kw(),n=files[cur]?.lang;if(syn[n]&&/loop|cond|vars/.test(intent(q)))return`Example in ${n}:\n${code(k,syn[n])}`;return{loop:`Loop:\n${k[0]} i = 0\n${k[4]} i < 3 {\n    ${k[1]} i\n    i = i + 1\n}`,cond:`Condition:\n${k[2]} x > 5 {\n    ${k[1]} "big"\n} ${k[3]} {\n    ${k[1]} "small"\n}`,vars:`Variables:\n${k[0]} a = 5\n${k[5]} b = 2.5\n${k[6]} name = "Ali"\n${k[7]} ok = true`,error:res?.error?`Line ${res.error.line}: ${res.error.msg}\nTry: ${suggest()}`:'Run your file first. If there is an error I will explain it.',lang:'Open Languages, type your own words, then press Save language.',opt:'5 + 10 is folded to 15, and values that are never used are removed. See the Compiler lab.',hello:'Hello! Ask me about loops, conditions, variables or errors.'}[intent(q)]||'I only know this project. Ask about loops, conditions, variables, errors or languages.'}
$('#bot').onclick=()=>{$('#chat').hidden=!$('#chat').hidden;$('#ask').focus()};
/* Lingo writes code: understands the task, then prints it with the chosen language's own rules */
const CORE={declare:'{type} {name} = {value}',assign:'{name} = {value}',print:'print {value}',if:'if {cond} {',else:'} else {',loop:'while {cond} {',end:'}'};
function write(q){const low=q.toLowerCase(),name=Object.keys(langs).find(n=>n!='Standard'&&low.includes(n.toLowerCase()))||files[cur]?.lang||'Standard',k=langs[name],T=syn[name]||{...CORE,print:k[1]+' {value}',if:k[2]+' {cond} {',else:'} '+k[3]+' {',loop:k[4]+' {cond} {'};
const out=[];let d=0;const put=(r,m={})=>{if(r=='end'||r=='else')d--;out.push('    '.repeat(Math.max(d,0))+fill(T[r],m));if(['if','loop','else'].includes(r))d++};
const V=(n,v)=>put('declare',{type:k[0],name:n,value:v}),S=(n,v)=>put('assign',{name:n,value:v}),P=v=>put('print',{value:v}),loop=(c,f)=>{put('loop',{cond:c});f();put('end')},N=(low.match(/\d+/g)||[]).map(Number),last=N.at(-1);
if(/factorial/.test(low)){V('result',1);V('i',1);loop('i <= '+(last??5),()=>{S('result','result * i');S('i','i + 1')});P('result')}
else if(/table|pahara/.test(low)){V('i',1);loop('i <= 10',()=>{P(`${last??2} * i`);S('i','i + 1')})}
else if(/sum|total|jama/.test(low)){V('total',0);V('i',N.length>1?N[0]:1);loop('i <= '+(last??10),()=>{S('total','total + i');S('i','i + 1')});P('total')}
else if(/even|odd|juft|taaq/.test(low)){V('i',/odd|taaq/.test(low)?1:2);loop('i <= '+(last??20),()=>{P('i');S('i','i + 2')})}
else if(/bara|greater|largest|max/.test(low)){V('a',N[0]??8);V('b',N[1]??5);put('if',{cond:'a > b'});P('a');put('else');P('b');put('end')}
else if(/countdown|ulti|reverse/.test(low)){V('i',last??10);loop('i >= 1',()=>{P('i');S('i','i - 1')})}
else if(/\btak\b|\bto\b|numbers|ginti|count/.test(low)&&N.length){V('i',N.length>1?N[0]:1);loop('i <= '+last,()=>{P('i');S('i','i + 1')})}
else if(/hello|salam/.test(low)&&/print|likh|code|program/.test(low))P('"Hello World"');else return null;
return{name,text:out.join('\n')}}
function teach(q){const found=[...q.matchAll(/^\s*(declare|assign|print|if|else|loop|end)\s*:\s*(.+?)\s*$/gim)];if(!found.length)return null;const T={...(syn['My syntax']||RULES)};found.forEach(m=>T[m[1].toLowerCase()]=m[2]);const bad=badRules(T);if(bad)return'I could not use that: '+bad;syn['My syntax']=T;langs['My syntax']=STD;library();api('/api/save',STD,'lang:My syntax','',JSON.stringify(T)).catch(()=>{});if(files[cur]){$('#lang').value='My syntax';files[cur].lang='My syntax';paint()}return'Learned it. I saved your rules as “My syntax”. Now ask me for a program.'}
function say(text,who=''){const p=document.createElement('p');p.className=who;p.textContent=text;$('#msgs').append(p);$('#msgs').scrollTop=1e9;return p}
say('Hi! Ask for a program: sum 1 to 10, factorial of 5, table of 7, even numbers, bigger number, countdown. Teach me syntax like “print: say {value}”.');
$('#ask').onkeydown=e=>{const q=e.target.value.trim();if(e.key!='Enter'||!q)return;say(q,'me');e.target.value='';const low=q.toLowerCase();if(/convert|badal|tabdeel/.test(low)){const t=/python/.test(low)?'py':/javascript|\bjs\b/.test(low)?'js':/c\+\+|java/.test(low)?'':/\bc\b/.test(low)?'c':'';if(!t)return say('I can convert to C, Python or JavaScript. Say: convert to python.');convertFile(t).then(n=>say(n?`Done. ${n} is open in the editor. Press Download to save it.`:'I could not convert it. Open your source file and check the Problems tab.'));return}const taught=teach(q);if(taught)return say(taught);const c=write(q);if(!c)return say(answer(q));
const p=say(`Here is your code in ${c.name}:\n\n${c.text}`),b=document.createElement('button');b.className='go';b.textContent='Put it in the editor';b.onclick=()=>{newFile(prompt('File name','lingo.lang'),c.name);if(files[cur]){src.value=files[cur].code=c.text;paint();store().catch(()=>{})}};p.append(document.createElement('br'),b)};
/* concepts module */
function see(){const t=$('#expr').value.match(/\d+|[A-Za-z_]\w*|\S/g)||[];let p=2,n=0,bad=t[1]!='=';const tac=[];
const fac=()=>{const x=t[p++];if(x=='('){const v=add();p++;return v}if(!/^\w+$/.test(x||''))bad=true;return{v:x}},op=(next,ops)=>()=>{let a=next();while(ops.includes(t[p])){const o=t[p++];a={v:o,a,b:next()}}return a},add=op(op(fac,['*','/']),['+','-']),root=add();
if(bad||p<t.length)return $('#vis').innerHTML='<div class="box">Write it like: x = 2 + 3 * 4</div>';
let col=0,svg='',edges='';const draw=(q,d)=>{if(q.a){const a=draw(q.a,d+1),b=draw(q.b,d+1),x=(a+b)/2;edges+=`<path d="M${x} ${40+d*70}L${a} ${110+d*70}M${x} ${40+d*70}L${b} ${110+d*70}"/>`;svg+=`<g transform="translate(${x} ${40+d*70})"><circle r="22"/><text y="6">${esc(q.v)}</text></g>`;return x}const x=40+col++*70;svg+=`<g transform="translate(${x} ${40+d*70})"><circle r="22"/><text y="6">${esc(q.v)}</text></g>`;return x};draw(root,0);
const gen=q=>{if(!q.a)return q.v;const a=gen(q.a),b=gen(q.b),r='t'+ ++n;tac.push([r,a,q.v,b]);return r},end=gen(root),known={},opt=tac.map(([r,a,o,b])=>{a=known[a]??a;b=known[b]??b;if(/^\d+$/.test(a)&&/^\d+$/.test(b)){known[r]=String(Math.trunc({'+':+a+ +b,'-':a-b,'*':a*b,'/':a/b}[o]));return null}return`${r} = ${a} ${o} ${b}`}).filter(Boolean);
const chips=a=>a.map((x,i)=>`<span class="chip" style="animation-delay:${i*.12}s">${esc(x)}</span>`).join('');
$('#vis').innerHTML=[['Lexical analysis: characters become tokens',chips(t)],['Syntax analysis: tokens become a tree (× and ÷ go deeper, so they run first)',`<svg class="tree" viewBox="0 0 ${Math.max(400,col*70+20)} ${80+Math.ceil(col)*60}">${edges}${svg}</svg>`],['Symbol table: names the compiler remembers',chips([t[0]+' : number'])],['Three-Address Code: one operation per line',chips([...tac.map(([r,a,o,b])=>`${r} = ${a} ${o} ${b}`),t[0]+' = '+end])],['Constant folding: work done before running',chips([...opt,t[0]+' = '+(known[end]??end)])]].map((x,i)=>`<div class="box step" style="animation-delay:${i*.25}s"><h3>${x[0]}</h3><div class="row">${x[1]}</div></div>`).join('')}
$('#see').onclick=see;$('#expr').onkeydown=e=>{if(e.key=='Enter')see()};see();
/* 3D compiler pipeline */
function pipe3d(cv,far){if(!window.THREE)return;const R=new THREE.WebGLRenderer({canvas:cv,alpha:true,antialias:true}),sc=new THREE.Scene(),cam=new THREE.PerspectiveCamera(45,1,.1,100),col=['#f0d5af','#b67a42','#d9a066','#f0d5af','#a9bfd3','#c98c52'];
const label=(t,c,s)=>{const k=document.createElement('canvas');k.width=256;k.height=96;const g=k.getContext('2d');g.font='700 40px monospace';g.textAlign='center';g.fillStyle=c;g.shadowColor=c;g.shadowBlur=14;g.fillText(t,128,60);const m=new THREE.Sprite(new THREE.SpriteMaterial({map:new THREE.CanvasTexture(k),transparent:true}));m.scale.set(s,s*.375,1);sc.add(m);return m};
const rings=['LEXER','PARSER','SEMANTIC','TAC','OPTIMIZE','OUTPUT'].map((n,i)=>{const m=new THREE.Mesh(new THREE.TorusGeometry(1.15,.07,12,60),new THREE.MeshBasicMaterial({color:col[i]}));const two=cv.clientWidth&&cv.clientWidth/cv.clientHeight<2;m.position.set(two?(i%3-1)*2.7:(i-2.5)*2.3,two?(i<3?1.5:-1.5):0,0);m.rotation.y=1.15;sc.add(m);label(n,col[i],2.4).position.set(m.position.x,m.position.y+(two?(i<3?1.45:-1.45):(i%2?-1.75:1.75)),0);return m});
const toks=['whole','x','=','5','+','10','15','{ }'].map((t,i)=>label(t,col[i%6],1.8));
(function f(now){requestAnimationFrame(f);const w=cv.clientWidth,h=cv.clientHeight;if(!w||cv.closest('.off'))return;if(cv.dataset.s!=w+'x'+h){cv.dataset.s=w+'x'+h;R.setSize(w,h,false);cam.aspect=w/h;cam.updateProjectionMatrix()}
const t=now/1000,d=cam.aspect<2?Math.max(far,11/cam.aspect):far;cam.position.set(Math.sin(t*.25)*d*.2,.8,d);cam.lookAt(0,0,0);rings.forEach((r,i)=>r.rotation.x=t*.6+i);toks.forEach((s,i)=>{const u=(t*.55+i*.75)%6,j=Math.floor(u),a=rings[j].position,b=rings[(j+1)%6].position;s.position.lerpVectors(a,b,u-j);s.position.z=Math.cos(u*3+i)*.5});R.render(sc,cam)})(0)}
go('home');pipe3d($('#t1'),8.6);pipe3d($('#t2'),6.6);
/* moving token network */
const cv=$('#net'),g=cv.getContext('2d'),C=['#f0d5af','#b67a42','#d9a066','#f0d5af'],P=Array.from({length:45},(_,i)=>({x:Math.random(),y:Math.random(),a:(Math.random()-.5)/900,b:(Math.random()-.5)/900,t:['int','{ }','=','+','if','<>','42',';'][i%8]}));
(function draw(){requestAnimationFrame(draw);const w=cv.clientWidth,h=cv.clientHeight;if(!w)return;if(cv.width!=w){cv.width=w;cv.height=h}g.clearRect(0,0,w,h);g.font='14px JetBrains Mono';P.forEach((p,i)=>{p.x+=p.a;p.y+=p.b;if(p.x<0||p.x>1)p.a*=-1;if(p.y<0||p.y>1)p.b*=-1;g.fillStyle=g.strokeStyle=C[i%4];g.globalAlpha=.6;g.fillText(p.t,p.x*w,p.y*h);g.globalAlpha=.15;P.slice(i+1).forEach(q=>{if(Math.hypot((p.x-q.x)*w,(p.y-q.y)*h)<130){g.beginPath();g.moveTo(p.x*w,p.y*h);g.lineTo(q.x*w,q.y*h);g.stroke()}})})})();
(async()=>{try{(await(await fetch('/api/projects')).text()).split('\x1e').filter(Boolean).forEach(r=>{const[n,k,text,used]=r.split('\x1f');if(n.startsWith('lang:')){langs[n.slice(5)]=k.split(',');try{syn[n.slice(5)]=JSON.parse(text)}catch{}}else{const lang=langs[used]?used:Object.keys(langs).find(l=>langs[l].join()==k);if(!lang)langs[n+' words']=k.split(',');files[n]={code:text,lang:lang||n+' words'}}})}catch{}
library();if(!Object.keys(files).length)files['main.lang']={lang:'Standard',code:sample(STD)};openFile(Object.keys(files)[0]);go('home')})();

/* projects: websites run in the browser, source converts to other languages */
const ext=p=>p.split('.').pop().toLowerCase(),isSite=p=>['html','css','js'].includes(ext(p));
function starter(p,lang){const e=ext(p),T=syn[lang]||RULES;if(e=='html')return'<!doctype html>\n<html>\n<head>\n    <meta charset="utf-8">\n    <title>My website</title>\n    <link rel="stylesheet" href="style.css">\n</head>\n<body>\n    <h1>Hello</h1>\n    <button id="go">Click me</button>\n    <script src="script.js"></script>\n</body>\n</html>';
if(e=='css')return'body {\n    font-family: system-ui;\n    text-align: center;\n    padding: 40px;\n}';if(e=='js')return"document.getElementById('go').onclick = () => document.body.append('It works');";
if(e=='web')return[['title','My App'],['heading','Welcome'],['button','Start']].map(([r,v])=>fill(T[r],{value:`"${v}"`})).join('\n');return null}
async function saveAs(p,text,lang='Standard'){files[p]={...files[p],lang,code:text};const r=await(await api('/api/save',langs[lang]||STD,p,text,lang)).json();if(!r.ok)throw 0}
async function build(t){const f=files[cur];const out=await(await api('/api/to/'+t,kw(),'',header(f.lang)+f.code)).text();if(out.startsWith('{')){res=JSON.parse(out);ptab='Problems';panel();return null}return out}
async function convertFile(t){if(!files[cur]||isSite(cur)||['c','py','cpp','java','web'].includes(ext(cur))){toast('Open a source file written in your language');return null}const out=await build(t);if(out==null)return null;const p=cur.replace(/\.[^.\/]*$/,'')+'.'+t,lang=files[cur].lang;if(files[p]&&!confirm('Replace '+p+'?'))return null;await saveAs(p,out);go('editor');openFile(p);return p}
const webHtml=async()=>(await api('/api/web',kw(),'',header(files[cur].lang)+files[cur].code)).text();
const run0=run;run=async()=>{const p=cur;if(!files[p])return toast('Create a file first');
if(['c','py','cpp','java'].includes(ext(p)))return toast('This is converted code. Download it and run it with its own tool.');
if(!isSite(p)&&ext(p)!='web')return run0();
const tab=window.open('about:blank');if(!tab)return toast('Allow pop-ups for localhost, then press Run again');
try{const dir=p.includes('/')?p.slice(0,p.lastIndexOf('/')+1):'';let open=p;
if(ext(p)=='web'){const h=await webHtml(),m=h.match(/ERR (.*)/);if(m){tab.close();return toast(m[1])}open=p.replace(/web$/,'html');await saveAs(open,h)}
else{for(const n in files)if(n.startsWith(dir)&&isSite(n))await saveAs(n,files[n].code);if(ext(p)!='html')open=dir+'index.html';if(!files[open]){tab.close();return toast('Add an index.html file in this folder')}}
tree();tab.location='/site/'+open;$('#out').textContent='Running at '+location.origin+'/site/'+open}catch{tab.close();toast('Server is not running')}};
$('#run').onclick=()=>run();
$('#del').insertAdjacentHTML('afterend','<button id="site">+ Website</button><select id="target" aria-label="Convert to"><option value="py">Python</option><option value="c">C</option><option value="js">JavaScript</option></select><button id="conv">Convert</button><button id="down">Download</button>');
$('#conv').onclick=()=>convertFile($('#target').value).catch(()=>toast('Server is not running'));
$('#site').onclick=async()=>{const d=(prompt('Website folder name','mysite')||'').trim();if(!/^[\w-]{1,30}$/.test(d))return;try{for(const n of['style.css','script.js','index.html']){const p=d+'/'+n;if(!files[p])await saveAs(p,starter(p,'Standard'))}openFile(d+'/index.html')}catch{toast('Server is not running')}};
$('#down').onclick=async()=>{if(!files[cur])return;let name=cur.split('/').pop(),text=files[cur].code;try{if(ext(cur)=='web'){text=await webHtml();name=name.replace(/web$/,'html')}else if(!isSite(cur)&&!['c','py','cpp','java'].includes(ext(cur))){const t=$('#target').value;text=await build(t);if(text==null)return;name=name.replace(/\.[^.]*$/,'')+'.'+t}}catch{return toast('Server is not running')}
const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text]));a.download=name;a.click()};

/* syntax tree, rename and whole-project ZIP */
$('#gbtn').insertAdjacentHTML('beforebegin','<button id="astbtn" class="go">Show syntax tree (AST)</button> ');
$('#astbtn').onclick=async()=>{if(!files[cur]||isSite(cur))return toast('Open a source file in the editor first');try{const t=await build('ast');if(t==null)return toast('Fix the error first. See Problems in the editor.');const pre=document.createElement('pre');pre.textContent=t;$('#gram').replaceChildren(pre)}catch{toast('Server is not running')}};
$('#del').insertAdjacentHTML('beforebegin','<button id="ren">Rename</button>');$('#target').insertAdjacentHTML('beforeend','<option value="cpp">C++</option><option value="java">Java</option>');$('#down').insertAdjacentHTML('afterend','<button id="zip">Project ZIP</button>');
$('#ren').onclick=async()=>{const old=cur;if(!files[old])return;const dir=old.includes('/')?old.slice(0,old.lastIndexOf('/')+1):'',n=(prompt('New name',old.slice(dir.length))||'').trim();if(!n)return;if(!/^[\w.-]{1,30}$/.test(n))return toast('Use letters, numbers, dot, dash');const p=dir+n;if(files[p])return toast('That file already exists');
try{await saveAs(p,files[old].code,files[old].lang);await api('/api/delete',kw(),old);delete files[old];openFile(p)}catch{toast('Server is not running')}};
const crc=b=>{let c=-1;for(const x of b){c^=x;for(let i=0;i<8;i++)c=c>>>1^(0xEDB88320&-(c&1))}return~c>>>0};
function zipOf(list){const enc=new TextEncoder,parts=[],dir=[];let off=0;const rec=a=>{const b=[];for(const[v,n]of a)for(let i=0;i<n;i++)b.push(v>>>8*i&255);return new Uint8Array(b)};
for(const[name,text]of list){const n=enc.encode(name),d=enc.encode(text),c=crc(d),common=[[20,2],[2048,2],[0,2],[0,2],[33,2],[c,4],[d.length,4],[d.length,4],[n.length,2],[0,2]];
parts.push(rec([[0x04034b50,4],...common]),n,d);dir.push(rec([[0x02014b50,4],[20,2],...common,[0,2],[0,2],[0,2],[0,4],[off,4]]),n);off+=30+n.length+d.length}
const size=dir.reduce((s,x)=>s+x.length,0);return new Blob([...parts,...dir,rec([[0x06054b50,4],[0,2],[0,2],[list.length,2],[list.length,2],[size,4],[off,4],[0,2]])],{type:'application/zip'})}
$('#zip').onclick=()=>{const a=document.createElement('a');a.href=URL.createObjectURL(zipOf(Object.entries(files).map(([n,f])=>[n,f.code])));a.download='my-project.zip';a.click()};

/* input box and step-through execution */
$('#ptabs').insertAdjacentHTML('afterend','<input id="stdin" placeholder="Input values for input, e.g. 5 10" aria-label="Program input">');
$('#gbtn').insertAdjacentHTML('beforebegin','<button id="stepbtn" class="go">Step through execution</button> ');
$('#stepbtn').onclick=()=>{const t=res?.trace;if(!t?.length)return toast('Run a program with variables first');let i=0;
$('#gram').innerHTML='<button id="prev1">Back</button> <button id="next1" class="go">Next step</button> <span id="count"></span><h3 id="now"></h3><table id="vars"></table>';
const show=()=>{const v={};t.slice(0,i+1).forEach(x=>{const[n,...r]=x.slice(x.indexOf(';')+1).split(' = ');v[n]=r.join(' = ')});$('#count').textContent=`Step ${i+1} of ${t.length}`;$('#now').textContent='Line '+t[i].replace(';',': ');
$('#vars').innerHTML='<tr><th>Variable<th>Value</tr>'+Object.entries(v).map(([n,x])=>`<tr><td>${esc(n)}<td>${esc(x)}`).join('')};
$('#next1').onclick=()=>{i=Math.min(i+1,t.length-1);show()};$('#next1').insertAdjacentHTML('afterend',' <button id="cont">Continue to breakpoint</button>');$('#cont').onclick=()=>{const j=t.findIndex((x,k)=>k>i&&bps.has(cur+':'+parseInt(x)));if(j<0)return toast('No later breakpoint. Click a line number in the editor to set one.');i=j;show()};$('#prev1').onclick=()=>{i=Math.max(i-1,0);show()};show()};

/* breakpoints and drag-and-drop page builder */
$('#nums').onclick=e=>{const n=e.target.dataset.n;if(!n)return;const k=cur+':'+n;bps.has(k)?bps.delete(k):bps.add(k);paint()};
const BLOCKS={Heading:['h1','My heading'],Text:['p','Some text'],Button:['button','Click me'],Link:['a','A link'],Box:['section','A section'],Field:['input','Your name']};
document.body.insertAdjacentHTML('beforeend',`<div id="builder" hidden><div class="box"><h3>Page builder</h3><p>Drag a block onto the page. Click its text to edit. Double-click to remove.</p><div class="bar">${Object.keys(BLOCKS).map(n=>`<button draggable="true" data-b="${n}">${n}</button>`).join('')}<label>Page color <input type="color" id="bg" value="#ffffff"></label></div><div id="canvas"></div><div class="bar"><button class="go" id="bsave">Save as website</button><button id="bclose">Close</button></div></div></div>`);
$('#zip').insertAdjacentHTML('afterend','<button id="bopen">Page builder</button>');$('#ide').append($('#builder'));
$('#bopen').onclick=()=>$('#builder').hidden=false;$('#bclose').onclick=()=>$('#builder').hidden=true;
$('#builder').ondragstart=e=>e.dataTransfer.setData('text',e.target.dataset.b||'');$('#canvas').ondragover=e=>e.preventDefault();
$('#canvas').ondrop=e=>{e.preventDefault();const b=BLOCKS[e.dataTransfer.getData('text')];if(!b)return;const el=document.createElement('div');el.dataset.t=b[0];el.textContent=b[1];el.contentEditable=true;el.ondblclick=()=>el.remove();$('#canvas').append(el)};
$('#bg').oninput=e=>$('#canvas').style.background=e.target.value;
$('#bsave').onclick=async()=>{const d=(prompt('Website folder name','built')||'').trim();if(!/^[\w-]{1,30}$/.test(d))return;const body=[...$('#canvas').children].map(c=>{const t=c.dataset.t,x=esc(c.textContent);return t=='input'?`<input placeholder="${x}">`:t=='a'?`<a href="#">${x}</a>`:`<${t}>${x}</${t}>`}).join('\n    ');
try{await saveAs(d+'/style.css',`body {\n    font-family: system-ui;\n    max-width: 700px;\n    margin: auto;\n    padding: 32px;\n    background: ${$('#bg').value};\n}`);await saveAs(d+'/index.html',`<!doctype html>\n<html>\n<head>\n    <meta charset="utf-8">\n    <link rel="stylesheet" href="style.css">\n</head>\n<body>\n    ${body}\n</body>\n</html>`);$('#builder').hidden=true;openFile(d+'/index.html');toast('Website created. Press Run to open it.')}catch{toast('Server is not running')}};


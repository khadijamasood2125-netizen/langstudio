/* LANGSTUDIO engine: lex -> parse+semantic -> TAC -> optimize -> run. argv[1]="int,print,if,else,while"; source on stdin */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#define N 4000
typedef struct { int line; char type[10], s[64]; } Tok;
typedef struct { char op[4], d[64], a[64], b[64]; int dead, ln; } Ins;
static Tok T[N]; static int nt, p, depth;
static Ins C[N]; static int nc, tmp, lab, nout;
static char kw[11][64], sym[500][64], out[200][128]; static int ns;
static char warns[2000];
static char tr[400][128]; static int ntr, asz[500], usesin; static long long inv[100]; static int nin, inpos;
static char fname[50][64]; static int fargs[50], nf, base, infn;
static int fnid(const char *n){ for(int i=0;i<nf;i++) if(!strcmp(fname[i],n)) return i; return -1; }
static int sizeidx(const char *n){ for(int i=0;i<ns;i++) if(!strcmp(sym[i],n)) return asz[i]; return 0; }

static void js(const char *s){ putchar('"'); for(;*s;s++){ if(*s=='"'||*s=='\\') printf("\\%c",*s); else if((unsigned char)*s<32) putchar(' '); else putchar(*s);} putchar('"'); }
static void text(Ins *i,char *o){
  if(!strcmp(i->op,"=")) sprintf(o,"%s = %s",i->d,i->a);
  else if(i->op[0]=='p') sprintf(o,"print %s",i->a);
  else if(!strcmp(i->op,"lbl")) sprintf(o,"%s:",i->d);
  else if(!strcmp(i->op,"arg")) sprintf(o,"param %s",i->a);
  else if(!strcmp(i->op,"fpa")) sprintf(o,"receive %s",i->d);
  else if(!strcmp(i->op,"cal")) sprintf(o,"%s = call %s, %s",i->d,i->a,i->b);
  else if(!strcmp(i->op,"ret")) sprintf(o,"return %s",i->a);
  else if(!strcmp(i->op,"in")) sprintf(o,"%s = input",i->d);
  else if(!strcmp(i->op,"arr")) sprintf(o,"array %s[%s]",i->d,i->a);
  else if(!strcmp(i->op,"get")) sprintf(o,"%s = %s[%s]",i->d,i->a,i->b);
  else if(!strcmp(i->op,"set")) sprintf(o,"%s[%s] = %s",i->d,i->a,i->b);
  else if(!strcmp(i->op,"chk")) sprintf(o,"check %s < %s",i->a,i->b);
  else if(!strcmp(i->op,"jmp")) sprintf(o,"goto %s",i->d);
  else if(!strcmp(i->op,"jz")) sprintf(o,"ifFalse %s goto %s",i->a,i->d);
  else sprintf(o,"%s = %s %s %s",i->d,i->a,i->op,i->b);
}
static void code(void){ char l[256]; int first=1; putchar('['); for(int i=0;i<nc;i++) if(!C[i].dead){ text(&C[i],l); if(!first) putchar(','); js(l); first=0; } putchar(']'); }
static char *tac; 
static void finish(const char *phase,int line,const char *msg,const char *hint){
  printf("{\"ok\":%s,\"tokens\":[",phase?"false":"true");
  for(int i=0;i<nt;i++){ printf("%s[%d,\"%s\",",i?",":"",T[i].line,T[i].type); js(T[i].s); putchar(']'); }
  printf("],\"error\":");
  if(phase){ printf("{\"phase\":\"%s\",\"line\":%d,\"msg\":",phase,line); js(msg); printf(",\"hint\":"); js(hint); putchar('}'); } else printf("null");
  printf(",\"tac\":%s,\"opt\":",tac?tac:"[]"); code();
  printf(",\"output\":["); for(int i=0;i<nout;i++){ if(i) putchar(','); js(out[i]); } printf("],\"warnings\":"); js(warns); printf(",\"trace\":["); for(int i=0;i<ntr;i++){ if(i) putchar(','); js(tr[i]); } puts("]}"); exit(0);
}
#define LINE (p<nt?T[p].line:(nt?T[nt-1].line:1))
static void err(const char *ph,const char *m,const char *h){ finish(ph,LINE,m,h); }

static void lex(const char *s){
  int line=1;
  while(*s){
    if(*s=='\n'){ line++; s++; continue; }
    if(isspace((unsigned char)*s)){ s++; continue; }
    if(s[0]=='/'&&s[1]=='/'){ while(*s&&*s!='\n') s++; continue; }
    if(nt>=N) finish("Lexical",line,"Program is too long","Split it into smaller programs");
    Tok *t=&T[nt]; t->line=line; int n=0; const char *type;
    if(isalpha((unsigned char)*s)||*s=='_'){
      while((isalnum((unsigned char)*s)||*s=='_')&&n<30) t->s[n++]=*s++;
      if(isalnum((unsigned char)*s)||*s=='_') finish("Lexical",line,"Name is longer than 30 characters","Use a shorter name");
      t->s[n]=0; type="ID"; for(int k=0;k<11;k++) if(!strcmp(t->s,kw[k])) type="KEYWORD";
    } else if(isdigit((unsigned char)*s)){
      while(isdigit((unsigned char)*s)&&n<9) t->s[n++]=*s++;
      if(*s=='.'&&isdigit((unsigned char)s[1])){ t->s[n++]=*s++; while(isdigit((unsigned char)*s)&&n<16) t->s[n++]=*s++; }
      if(isalnum((unsigned char)*s)) finish("Lexical",line,"Invalid or too large number","Use at most 9 digits, not followed by letters");
      type="NUMBER";
    } else if(*s=='"'){
      s++; while(*s&&*s!='"'&&*s!='\n'&&n<60) t->s[n++]=*s++;
      if(*s!='"') finish("Lexical",line,"String is not closed or is too long","Add a closing quote (max 60 characters)");
      s++; type="STRING";
    } else if(strchr("=!<>",*s)&&s[1]=='='){ t->s[n++]=*s++; t->s[n++]=*s++; type="OPERATOR"; }
    else if(strchr("+-*/=<>",*s)){ t->s[n++]=*s++; type="OPERATOR"; }
    else if(strchr("(){}[],",*s)){ t->s[n++]=*s++; type="SYMBOL"; }
    else finish("Lexical",line,"Unknown character","Remove it; statements need no semicolon");
    t->s[n]=0; strcpy(t->type,type); nt++;
  }
}
static int is(const char *s){ return p<nt&&strcmp(T[p].type,"STRING")&&!strcmp(T[p].s,s); }
static void need(const char *s){ if(!is(s)){ char m[80]; sprintf(m,"Expected '%s'",s); err("Syntax",m,"Check the structure of this statement"); } p++; }
static void emit(const char *op,const char *d,const char *a,const char *b){
  if(nc>=N) err("Code generation","Program generates too many instructions","Make it smaller");
  Ins *i=&C[nc++]; i->ln=p>0?T[p-1].line:1; strcpy(i->op,op); strcpy(i->d,d); strcpy(i->a,a); strcpy(i->b,b);
}
static char st[500];
static int find(const char *n){ for(int i=base;i<ns;i++) if(!strcmp(sym[i],n)) return st[i]; return 0; }
static char orx(char *r);
#include "convert.c"
static int declflag, condat;
static void binary(char *r,const char *op,const char *right){ char d[64]; sprintf(d,"%%%d",++tmp); emit(op,d,r,right); strcpy(r,d); }
static int isnum(char t){ return t=='i'||t=='f'; }
static void want(int ok,const char *m){ if(!ok) err("Semantic",m,"Check the data types on this line"); }
static char factor(char *r){ char t='i';
  if(++depth>200) err("Syntax","Expression is nested too deeply","Break it into steps");
  if(p>=nt) err("Syntax","Unexpected end of program","Complete the last statement");
  if(!strcmp(T[p].type,"NUMBER")){ strcpy(r,T[p++].s); if(strchr(r,'.')) t='f'; }
  else if(!strcmp(T[p].type,"STRING")){ sprintf(r,"\"%.60s\"",T[p++].s); t='s'; }
  else if(is("true")||is("false")){ strcpy(r,is("true")?"1":"0"); p++; t='b'; }
  else if(is("input")){ p++; usesin=1; sprintf(r,"%%%d",++tmp); emit("in",r,"",""); }
  else if(!strcmp(T[p].type,"ID")&&fnid(T[p].s)>=0){ int id=fnid(T[p].s),na=0; char arg[8][64],cnt[16]; p++; need("(");
    while(!is(")")&&na<8){ want(orx(arg[na++])=='i',"Function arguments must be whole numbers"); if(!is(",")) break; p++; }
    need(")"); want(na==fargs[id],"Wrong number of arguments for this function"); for(int i=0;i<na;i++) emit("arg","",arg[i],"");
    sprintf(cnt,"%d",na); sprintf(r,"%%%d",++tmp); emit("cal",r,fname[id],cnt); }
  else if(!strcmp(T[p].type,"ID")){ char *n=T[p].s; t=find(n); want(t,"Variable used before declaration"); strcpy(r,T[p++].s);
    if(t=='A'){ char ix[64],sz[16]; need("["); want(orx(ix)=='i',"Array index must be a whole number"); need("]"); sprintf(sz,"%d",sizeidx(n)); emit("chk","",ix,sz); sprintf(r,"%%%d",++tmp); emit("get",r,n,ix); t='i'; } }
  else if(is("(")){ p++; t=orx(r); need(")"); }
  else if(is("-")){ p++; char x[64]; t=factor(x); want(isnum(t),"Minus needs a number"); strcpy(r,"0"); binary(r,"-",x); }
  else err("Syntax","Expected a value","Write a number, text, variable or ( expression )");
  depth--; return t;
}
static char term(char *r){ char t=factor(r); while(is("*")||is("/")){ char *o=T[p++].s,x[64]; char u=factor(x); want(isnum(t)&&isnum(u),"Arithmetic needs numbers"); if(u=='f') t='f'; binary(r,o,x); } return t; }
static char add(char *r){ char t=term(r); while(is("+")||is("-")){ char *o=T[p++].s,x[64]; char u=term(x); want(isnum(t)&&isnum(u),"Arithmetic needs numbers"); if(u=='f') t='f'; binary(r,o,x); } return t; }
static char cmp(char *r){ char t=add(r); if(is("==")||is("!=")||is("<")||is(">")||is("<=")||is(">=")){ char *o=T[p++].s,x[64]; char u=add(x);
  want((isnum(t)&&isnum(u))||(t==u&&(!strcmp(o,"==")||!strcmp(o,"!="))),"These types cannot be compared"); binary(r,o,x); t='b'; } return t; }
static char neg(char *r){ if(is(kw[10])){ p++; if(++depth>200) err("Syntax","Expression is nested too deeply","Simplify"); want(neg(r)=='b',"NOT needs a true/false value"); binary(r,"==","0"); depth--; return 'b'; } return cmp(r); }
static char andx(char *r){ char t=neg(r); while(is(kw[8])){ p++; char x[64]; want(neg(x)=='b'&&t=='b',"AND needs true/false values"); binary(r,"&",x); } return t; }
static char orx(char *r){ char t=andx(r); while(is(kw[9])){ p++; char x[64]; want(andx(x)=='b'&&t=='b',"OR needs true/false values"); binary(r,"|",x); } return t; }
static void assign(const char *n,char t){ char v[64]; need("="); int from=p; char u=orx(v); note(declflag?'d':'a',t,from,n); want(t==u||(t=='f'&&u=='i'),"Cannot assign a value of a different type");
  if(t=='f'&&u=='i') binary(v,"+","0.0"); emit("=",n,v,""); }
static void cond(char *v){ condat=p; want(orx(v)=='b',"Condition must be true or false"); }
static void stmt(void);
static void block(void){ int mark=ns; if(++depth>200) err("Syntax","Blocks are nested too deeply","Simplify"); need("{"); while(p<nt&&!is("}")) stmt(); need("}"); ns=mark; depth--; }
static void stmt(void){
  char v[64],l1[64],l2[64]; int ty=is(kw[0])?'i':is(kw[5])?'f':is(kw[6])?'s':is(kw[7])?'b':0;
  if(ty){ p++;
    if(p>=nt||strcmp(T[p].type,"ID")) err("Syntax","Expected a variable name","Example: type name = value");
    char *n=T[p].s; want(!find(n),"Variable is already declared"); p++;
    if(is("[")){ p++; int at=p; want(ty=='i',"Arrays hold whole numbers only"); if(p>=nt||strcmp(T[p].type,"NUMBER")||atoi(T[p].s)<1||atoi(T[p].s)>1000) err("Syntax","Array size must be 1 to 1000","Example: int a[5]");
      p++; need("]"); if(ns>=500) err("Semantic","Too many variables","Use fewer"); asz[ns]=atoi(T[at].s); st[ns]='A'; strcpy(sym[ns++],n); emit("arr",n,T[at].s,""); note('r','i',at,n); return; }
    declflag=1; assign(n,ty); declflag=0;
    if(ns>=500) err("Semantic","Too many variables","Use fewer"); st[ns]=ty; strcpy(sym[ns++],n);
  } else if(is(kw[1])){ p++; int from=p; char t=orx(v); note('p',t,from,0); emit(t=='b'?"prb":"prt","",v,"");
  } else if(is(kw[2])){ p++; sprintf(l1,"L%d",++lab); sprintf(l2,"L%d",++lab);
    cond(v); note('i','b',condat,0); emit("jz",l1,v,""); block(); emit("jmp",l2,"",""); emit("lbl",l1,"","");
    if(is(kw[3])){ p++; note('e',0,-1,0); block(); } note('}',0,-1,0); emit("lbl",l2,"","");
  } else if(is(kw[4])){ p++; sprintf(l1,"L%d",++lab); sprintf(l2,"L%d",++lab);
    emit("lbl",l1,"",""); cond(v); note('w','b',condat,0); emit("jz",l2,v,""); block(); note('}',0,-1,0); emit("jmp",l1,"",""); emit("lbl",l2,"","");
  } else if(is("func")){ p++;
    want(!infn&&depth==0,"Define functions outside other blocks");
    if(p>=nt||strcmp(T[p].type,"ID")) err("Syntax","Expected a function name","Example: func add(a, b) {");
    char *n=T[p].s,par[8][64],end[64]; int na=0,at,mark=ns,old=base; want(fnid(n)<0&&!find(n)&&nf<50,"This name is already used"); p++; at=p; need("(");
    while(p<nt&&!strcmp(T[p].type,"ID")&&na<8){ strcpy(par[na++],T[p++].s); if(!is(",")) break; p++; } need(")");
    strcpy(fname[nf],n); fargs[nf++]=na; sprintf(end,"L%d",++lab); sprintf(l1,"F_%.40s",n); emit("jmp",end,"",""); emit("lbl",l1,"","");
    base=ns; for(int i=0;i<na;i++){ want(!find(par[i])&&ns<500,"Parameter names must be different"); st[ns]='i'; strcpy(sym[ns++],par[i]); }
    for(int i=na-1;i>=0;i--) emit("fpa",par[i],"","");
    note('F','i',at,n); infn=1; block(); infn=0; note('Z',0,-1,0); emit("ret","","0",""); emit("lbl",end,"",""); base=old; ns=mark;
  } else if(is("return")){ p++; want(infn,"return can only be used inside a function"); int from=p; want(orx(v)=='i',"A function returns a whole number"); note('R','i',from,0); emit("ret","",v,"");
  } else if(p<nt&&!strcmp(T[p].type,"ID")&&fnid(T[p].s)>=0){ int from=p; factor(v); note('C','i',from,0);
  } else if(is("for")){ p++;
    if(p>=nt||strcmp(T[p].type,"ID")) err("Syntax","Expected a loop variable","Example: for i = 1 to 5 {");
    char *n=T[p].s,c[64]; want(!find(n),"Loop variable is already declared"); p++; need("="); int from=p,mark=ns;
    want(orx(v)=='i',"Loop start must be a whole number"); if(ns>=500) err("Semantic","Too many variables","Use fewer");
    st[ns]='i'; strcpy(sym[ns++],n); emit("=",n,v,""); need("to"); sprintf(l1,"L%d",++lab); sprintf(l2,"L%d",++lab); emit("lbl",l1,"","");
    want(orx(v)=='i',"Loop end must be a whole number"); strcpy(c,n); binary(c,"<=",v); emit("jz",l2,c,""); note('f','i',from,n); block();
    strcpy(c,n); binary(c,"+","1"); emit("=",n,c,""); emit("jmp",l1,"",""); emit("lbl",l2,"",""); note('}',0,-1,0); ns=mark;
  } else if(p<nt&&!strcmp(T[p].type,"ID")){
    char *n=T[p].s; char t=find(n); want(t,"Variable is not declared, or a keyword is misspelled"); p++;
    if(t=='A'){ char ix[64],sz[16]; need("["); int from=p; want(orx(ix)=='i',"Array index must be a whole number"); need("]"); need("="); want(orx(v)=='i',"Arrays hold whole numbers only");
      sprintf(sz,"%d",sizeidx(n)); emit("chk","",ix,sz); emit("set",n,ix,v); note('s','i',from,n); } else assign(n,t);
  } else err("Syntax","Statement cannot start here","Start with a keyword or a variable name");
}
static int lit(const char *s){ return s[0]=='"'||isdigit((unsigned char)s[0])||(s[0]=='-'&&isdigit((unsigned char)s[1])); }
static int calc(const char *o,const char *a,const char *b,char *r){
  typedef unsigned long long u; int eq=!strcmp(o,"=="),ne=!strcmp(o,"!=");
  if(a[0]=='"'){ sprintf(r,"%d",(!strcmp(a,b))^ne); return 1; }
  int f=strchr(a,'.')||strchr(b,'.'); double x=atof(a),y=atof(b),d=0; long long i=atoll(a),j=atoll(b),n=0;
  if(eq) n=x==y; else if(ne) n=x!=y; else if(!strcmp(o,"<")) n=x<y; else if(!strcmp(o,">")) n=x>y;
  else if(!strcmp(o,"<=")) n=x<=y; else if(!strcmp(o,">=")) n=x>=y; else if(*o=='&') n=i&&j; else if(*o=='|') n=i||j;
  else { if(*o=='/'&&(f?y==0:(!j||(j==-1&&i==LLONG_MIN)))) return 0;
    if(f){ d=*o=='+'?x+y:*o=='-'?x-y:*o=='*'?x*y:x/y; snprintf(r,63,"%.6f",d); if(strchr(r,'.')){ char *e=r+strlen(r)-1; while(*e=='0'&&e[-1]!='.') *e--=0; } return 1; }
    n=*o=='+'?(long long)((u)i+(u)j):*o=='-'?(long long)((u)i-(u)j):*o=='*'?(long long)((u)i*(u)j):i/j; }
  sprintf(r,"%lld",n); return 1;
}
static int isbin(Ins *i){ return strchr("+-*/=!<>&|",i->op[0])&&strcmp(i->op,"="); }
static int reads(Ins *i,const char *v){ return !i->dead&&(!strcmp(i->a,v)||!strcmp(i->b,v)); }
static void warnings(void){ for(int i=0;i<nc;i++){ if(strcmp(C[i].op,"=")||C[i].d[0]=='%') continue; int used=0;
  for(int j=0;j<nc;j++) used|=reads(&C[j],C[i].d);
  if(!used&&!strstr(warns,C[i].d)&&strlen(warns)<1800){ strcat(warns,C[i].d); strcat(warns," "); } } }
static void optimize(void){
  static char kn[N][64],kv[N][64]; int k=0;
  for(int i=0;i<nc;i++){ Ins *c=&C[i];            /* constant propagation + folding, per basic block */
    if(!strcmp(c->op,"lbl")){ k=0; continue; }
    char *x[2]={c->a,c->b}; for(int s=0;s<2;s++) for(int j=k-1;j>=0;j--) if(!strcmp(kn[j],x[s])){ if(*kv[j]) strcpy(x[s],kv[j]); break; }
    char r[64]; if(isbin(c)&&lit(c->a)&&lit(c->b)&&calc(c->op,c->a,c->b,r)){ strcpy(c->op,"="); strcpy(c->a,r); *c->b=0; }
    if(*c->d&&strcmp(c->op,"jz")&&strcmp(c->op,"jmp")&&k<N){ strcpy(kn[k],c->d); strcpy(kv[k],!strcmp(c->op,"=")&&lit(c->a)?c->a:""); k++; }
  }
  for(int changed=1;changed;){ changed=0;          /* dead code elimination */
    for(int i=0;i<nc;i++){ Ins *c=&C[i];
      if(c->dead||!(isbin(c)||!strcmp(c->op,"="))) continue;
      if(!strcmp(c->op,"/")&&!(lit(c->b)&&atof(c->b)!=0)) continue; /* keep possible divide-by-zero */
      int used=0; for(int j=0;j<nc;j++) used|=reads(&C[j],c->d);
      if(used) for(int j=i+1;j<nc;j++){ Ins *n=&C[j]; if(n->dead) continue;
        if(reads(n,c->d)||!strcmp(n->op,"lbl")||!strcmp(n->op,"jmp")||!strcmp(n->op,"jz")||!strcmp(n->op,"ret")) break;
        if(!strcmp(n->d,c->d)){ used=0; break; } }
      if(!used){ c->dead=1; changed=1; }
    }
  }
}
static void run(void){
  static char name[N][64],val[N][64]; int n=0; long steps=0;
  #define SLOT(s,q) { for(q=0;q<n&&strcmp(name[q],s);q++); if(q==n){ strcpy(name[n],s); strcpy(val[n++],"0"); } }
  #define GET(s,v) { if(lit(s)) strcpy(v,s); else { int k; SLOT(s,k); strcpy(v,val[k]); } }
  for(int i=0;i<nc;i++){ Ins *c=&C[i]; if(c->dead||!strcmp(c->op,"lbl")) continue;
    if(++steps>1000000) finish("Runtime",0,"Stopped: the loop seems to never end","Change the loop variable inside the loop");
    char a[64]="",b[64]="",r[64]; int q;
    if(c->op[0]=='j'){ if(c->op[1]=='z'){ GET(c->a,a); if(atoll(a)) continue; }
      for(int j=0;j<nc;j++){ if(!strcmp(C[j].op,"lbl")&&!strcmp(C[j].d,c->d)){ i=j; break; } } continue; }
    static char *fv[200]; static int fn[200],fpc[200],top,asp; static char args[2000][64],dest[200][64];
    if(!strcmp(c->op,"arr")) continue;
    if(!strcmp(c->op,"arg")){ if(asp>=2000) finish("Runtime",0,"Too many pending arguments","Simplify the call"); GET(c->a,args[asp]); asp++; continue; }
    if(!strcmp(c->op,"fpa")){ SLOT(c->d,q); strcpy(val[q],args[--asp]); continue; }
    if(!strcmp(c->op,"cal")){ if(top>=200) finish("Runtime",0,"Recursion is too deep","Check the condition that stops the recursion");
      fv[top]=malloc((size_t)(n+1)*64); memcpy(fv[top],val,(size_t)n*64); fn[top]=n; fpc[top]=i; strcpy(dest[top],c->d); top++;
      char to_[64]; snprintf(to_,64,"F_%.40s",c->a); for(int j=0;j<nc;j++){ if(!strcmp(C[j].op,"lbl")&&!strcmp(C[j].d,to_)){ i=j; break; } } continue; }
    if(!strcmp(c->op,"ret")){ char rv[64]; GET(c->a,rv); if(!top) continue; top--; n=fn[top]; memcpy(val,fv[top],(size_t)n*64); free(fv[top]); i=fpc[top]; SLOT(dest[top],q); strcpy(val[q],rv); continue; }
    if(n>=N-2) finish("Runtime",0,"Too much data","Use smaller arrays");
    if(!strcmp(c->op,"in")){ if(inpos>=nin) finish("Runtime",0,"Not enough input values","Type the numbers in the Input box, separated by spaces"); SLOT(c->d,q); sprintf(val[q],"%lld",inv[inpos++]); continue; }
    GET(c->a,a);
    if(!strcmp(c->op,"chk")){ GET(c->b,b); if(atoll(a)<0||atoll(a)>=atoll(b)) finish("Runtime",0,"Array index is out of bounds","Indexes start at 0 and end at size minus 1"); continue; }
    if(!strcmp(c->op,"get")){ char key[64],ix[64]; GET(c->b,ix); snprintf(key,64,"%.40s[%.20s]",c->a,ix); SLOT(key,q); strcpy(r,val[q]); SLOT(c->d,q); strcpy(val[q],r); continue; }
    if(!strcmp(c->op,"set")){ char key[64]; GET(c->b,b); snprintf(key,64,"%.40s[%.20s]",c->d,a); SLOT(key,q); strcpy(val[q],b); if(ntr<400) snprintf(tr[ntr++],128,"%d;%s = %s",c->ln,key,b); continue; }
    if(c->op[0]=='p'){ if(nout>=200) finish("Runtime",0,"Output limit reached","Print less");
      if(c->op[2]=='b') strcpy(out[nout++],atoll(a)?"true":"false"); else if(a[0]=='"') sprintf(out[nout++],"%.*s",(int)strlen(a)-2,a+1); else strcpy(out[nout++],a); continue; }
    if(!strcmp(c->op,"=")) strcpy(r,a); else { GET(c->b,b); if(!calc(c->op,a,b,r)) finish("Runtime",0,"Division by zero","Check the divisor before dividing"); }
    SLOT(c->d,q); strcpy(val[q],r); if(c->d[0]!='%'&&ntr<400) snprintf(tr[ntr++],128,"%d;%s = %s",c->ln,c->d,r);
  }
}
#include "syntax.c"
#include "tools.c"
static void userlines(char *src){
  static char core[60000]; char *p=src+8,*e,o[500]; int line=0; size_t n=0; core[0]=0;
  while(*p){ e=strchr(p,'\n'); if(e) *e=0; if(!strncmp(p,"@end",4)){ p=e?e+1:p+strlen(p); break; } addrule(p); p=e?e+1:p+strlen(p); }
  while(*p){ e=strchr(p,'\n'); if(e) *e=0; line++; const char *s=sp(p); o[0]=0;
    if(!strncmp(s,"for ",4)||!strncmp(s,"func ",5)||!strncmp(s,"return ",7)) snprintf(o,sizeof o,"%s",s); else if(*s&&strncmp(s,"//",2)&&!translate(s,o,0)&&!((strchr(s,'[')||strchr(s,'('))&&snprintf(o,sizeof o,"%s",s))) finish("Syntax",line,"This line does not match your language syntax","Compare it with the rules in the Languages page");
    n+=snprintf(core+n,sizeof core-n,"%s\n",o); if(n>=19000) finish("Syntax",line,"Program is too long","Make it shorter"); p=e?e+1:p+strlen(p); }
  strcpy(src,core);
}
int main(int argc,char **argv){
  static char src[20001],buf[65536*4];
  if(argc<2) return 1;
  { static char list[800]; int k=0; strncpy(list,argv[1],799); for(char *t=strtok(list,",");t&&k<11;t=strtok(NULL,",")) snprintf(kw[k++],64,"%s",t); if(k!=11) return 1; }
  if(argc>2){ if(argv[2][0]=='g'){ grammar(); return 0; } if(argv[2][0]=='w'){ web(); return 0; } to=argv[2][0]; }
  size_t len=fread(src,1,20000,stdin); src[len]=0;
  if(!strncmp(src,"@input ",7)){ char *e=strchr(src,'\n'); if(e){ *e=0; for(char *t=strtok(src+7," ,");t&&nin<100;t=strtok(NULL," ,")) inv[nin++]=atoll(t); memmove(src,e+1,strlen(e+1)+1); } }
  if(!strncmp(src,"@syntax\n",8)) userlines(src);
  lex(src); while(p<nt) stmt();
  { FILE *real=stdout; (void)real; size_t o=0; o+=sprintf(buf,"["); char l[256];
    for(int i=0;i<nc&&o<sizeof buf-600;i++){ text(&C[i],l); o+=sprintf(buf+o,"%s\"",i?",":""); for(char *s=l;*s;s++){ if(*s=='"'||*s=='\\') buf[o++]='\\'; buf[o++]=(unsigned char)*s<32?' ':*s; } buf[o++]='"'; }
    strcpy(buf+o,"]"); tac=buf; }
  if(to){ convert(); return 0; }
  warnings(); optimize(); run(); finish(NULL,0,"",""); return 0;
}

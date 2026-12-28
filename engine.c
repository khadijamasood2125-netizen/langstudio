/* LANGSTUDIO engine: lex -> parse+semantic -> TAC -> optimize -> run. argv[1]="int,print,if,else,while"; source on stdin */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#define N 4000
typedef struct { int line; char type[10], s[64]; } Tok;
typedef struct { char op[4], d[64], a[64], b[64]; int dead; } Ins;
static Tok T[N]; static int nt, p, depth;
static Ins C[N]; static int nc, tmp, lab, nout;
static char kw[11][64], sym[500][64], out[200][128]; static int ns;
static char warns[2000];

static void js(const char *s){ putchar('"'); for(;*s;s++){ if(*s=='"'||*s=='\\') printf("\\%c",*s); else if((unsigned char)*s<32) putchar(' '); else putchar(*s);} putchar('"'); }
static void text(Ins *i,char *o){
  if(!strcmp(i->op,"=")) sprintf(o,"%s = %s",i->d,i->a);
  else if(i->op[0]=='p') sprintf(o,"print %s",i->a);
  else if(!strcmp(i->op,"lbl")) sprintf(o,"%s:",i->d);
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
  printf(",\"output\":["); for(int i=0;i<nout;i++){ if(i) putchar(','); js(out[i]); } printf("],\"warnings\":"); js(warns); puts("}"); exit(0);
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
    else if(strchr("(){}",*s)){ t->s[n++]=*s++; type="SYMBOL"; }
    else finish("Lexical",line,"Unknown character","Remove it; statements need no semicolon");
    t->s[n]=0; strcpy(t->type,type); nt++;
  }
}
static int is(const char *s){ return p<nt&&strcmp(T[p].type,"STRING")&&!strcmp(T[p].s,s); }
static void need(const char *s){ if(!is(s)){ char m[80]; sprintf(m,"Expected '%s'",s); err("Syntax",m,"Check the structure of this statement"); } p++; }
static void emit(const char *op,const char *d,const char *a,const char *b){
  if(nc>=N) err("Code generation","Program generates too many instructions","Make it smaller");
  Ins *i=&C[nc++]; strcpy(i->op,op); strcpy(i->d,d); strcpy(i->a,a); strcpy(i->b,b);
}
static char st[500];
static int find(const char *n){ for(int i=0;i<ns;i++) if(!strcmp(sym[i],n)) return st[i]; return 0; }
static char orx(char *r);
static void binary(char *r,const char *op,const char *right){ char d[64]; sprintf(d,"%%%d",++tmp); emit(op,d,r,right); strcpy(r,d); }
static int isnum(char t){ return t=='i'||t=='f'; }
static void want(int ok,const char *m){ if(!ok) err("Semantic",m,"Check the data types on this line"); }
static char factor(char *r){ char t='i';
  if(++depth>200) err("Syntax","Expression is nested too deeply","Break it into steps");
  if(p>=nt) err("Syntax","Unexpected end of program","Complete the last statement");
  if(!strcmp(T[p].type,"NUMBER")){ strcpy(r,T[p++].s); if(strchr(r,'.')) t='f'; }
  else if(!strcmp(T[p].type,"STRING")){ sprintf(r,"\"%.60s\"",T[p++].s); t='s'; }
  else if(is("true")||is("false")){ strcpy(r,is("true")?"1":"0"); p++; t='b'; }
  else if(!strcmp(T[p].type,"ID")){ t=find(T[p].s); want(t,"Variable used before declaration"); strcpy(r,T[p++].s); }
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
static void assign(const char *n,char t){ char v[64]; need("="); char u=orx(v); want(t==u||(t=='f'&&u=='i'),"Cannot assign a value of a different type");
  if(t=='f'&&u=='i') binary(v,"+","0.0"); emit("=",n,v,""); }
static void cond(char *v){ want(orx(v)=='b',"Condition must be true or false"); }
static void stmt(void);
static void block(void){ int mark=ns; if(++depth>200) err("Syntax","Blocks are nested too deeply","Simplify"); need("{"); while(p<nt&&!is("}")) stmt(); need("}"); ns=mark; depth--; }
static void stmt(void){
  char v[64],l1[64],l2[64]; int ty=is(kw[0])?'i':is(kw[5])?'f':is(kw[6])?'s':is(kw[7])?'b':0;
  if(ty){ p++;
    if(p>=nt||strcmp(T[p].type,"ID")) err("Syntax","Expected a variable name","Example: type name = value");
    char *n=T[p].s; want(!find(n),"Variable is already declared"); p++; assign(n,ty);
    if(ns>=500) err("Semantic","Too many variables","Use fewer"); st[ns]=ty; strcpy(sym[ns++],n);
  } else if(is(kw[1])){ p++; char t=orx(v); emit(t=='b'?"prb":"prt","",v,"");
  } else if(is(kw[2])){ p++; sprintf(l1,"L%d",++lab); sprintf(l2,"L%d",++lab);
    cond(v); emit("jz",l1,v,""); block(); emit("jmp",l2,"",""); emit("lbl",l1,"","");
    if(is(kw[3])){ p++; block(); } emit("lbl",l2,"","");
  } else if(is(kw[4])){ p++; sprintf(l1,"L%d",++lab); sprintf(l2,"L%d",++lab);
    emit("lbl",l1,"",""); cond(v); emit("jz",l2,v,""); block(); emit("jmp",l1,"",""); emit("lbl",l2,"","");
  } else if(p<nt&&!strcmp(T[p].type,"ID")){
    char *n=T[p].s; char t=find(n); want(t,"Variable is not declared, or a keyword is misspelled"); p++; assign(n,t);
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
        if(reads(n,c->d)||!strcmp(n->op,"lbl")||!strcmp(n->op,"jmp")||!strcmp(n->op,"jz")) break;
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
    GET(c->a,a);
    if(c->op[0]=='p'){ if(nout>=200) finish("Runtime",0,"Output limit reached","Print less");
      if(c->op[2]=='b') strcpy(out[nout++],atoll(a)?"true":"false"); else if(a[0]=='"') sprintf(out[nout++],"%.*s",(int)strlen(a)-2,a+1); else strcpy(out[nout++],a); continue; }
    if(!strcmp(c->op,"=")) strcpy(r,a); else { GET(c->b,b); if(!calc(c->op,a,b,r)) finish("Runtime",0,"Division by zero","Check the divisor before dividing"); }
    SLOT(c->d,q); strcpy(val[q],r);
  }
}
#include "tools.c"
int main(int argc,char **argv){
  static char src[20001],buf[65536*4];
  if(argc<2) return 1;
  { static char list[800]; int k=0; strncpy(list,argv[1],799); for(char *t=strtok(list,",");t&&k<11;t=strtok(NULL,",")) snprintf(kw[k++],64,"%s",t); if(k!=11) return 1; }
  if(argc>2){ if(argv[2][0]=='g') grammar(); else web(); return 0; }
  size_t len=fread(src,1,20000,stdin); src[len]=0;
  lex(src); while(p<nt) stmt();
  { FILE *real=stdout; (void)real; size_t o=0; o+=sprintf(buf,"["); char l[256];
    for(int i=0;i<nc&&o<sizeof buf-600;i++){ text(&C[i],l); o+=sprintf(buf+o,"%s\"",i?",":""); for(char *s=l;*s;s++){ if(*s=='"'||*s=='\\') buf[o++]='\\'; buf[o++]=(unsigned char)*s<32?' ':*s; } buf[o++]='"'; }
    strcpy(buf+o,"]"); tac=buf; }
  warnings(); optimize(); run(); finish(NULL,0,"",""); return 0;
}

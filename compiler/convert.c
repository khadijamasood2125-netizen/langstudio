/* Transpiler: rebuilds C, Python or JavaScript from the checked program */
typedef struct { char k,t; int a; const char *n; } Ev; static Ev ev[N]; static int ne, to; /* to: c, p, j */
static void note(char k,char t,int a,const char *n){ if(ne<N){ ev[ne].k=k; ev[ne].t=t; ev[ne].a=a; ev[ne++].n=n; } }
typedef struct { char *s; char t; } Ex; static int q;
#define CF (to=='c'||to=='x')
static char *cat(const char *a,const char *b,const char *c){ char *r=malloc(strlen(a)+strlen(b)+strlen(c)+1); sprintf(r,"%s%s%s",a,b,c); return r; }
static const char *safe(const char *n){ static const char *bad=" for def int char float double if else while return print class from import in is let var const new function switch case long short void main and or not True False None str len abs idiv printf puts strcmp strcpy console this do break continue auto register static struct union enum goto sizeof typedef extern signed unsigned volatile default pass with yield lambda global del try except raise assert finally elif await async delete typeof export Math public private final byte package interface extends throw throws catch instanceof Main System String std func input read_int readInt require ";
  char key[80]; snprintf(key,80," %s ",n); return strstr(bad,key)?cat(n,"_",""):n; }
static int at(const char *s){ return q<nt&&strcmp(T[q].type,"STRING")&&!strcmp(T[q].s,s); }
static Ex orE(void);
static Ex prim(void){ Ex e={"0",'i'};
  if(!strcmp(T[q].type,"NUMBER")){ e.t=strchr(T[q].s,'.')?'f':'i'; e.s=cat(T[q].s,e.t=='i'&&CF?"LL":e.t=='i'&&to=='v'?"L":"",""); q++; }
  else if(!strcmp(T[q].type,"STRING")){ char b[140],*o=b; for(const char *s=T[q].s;*s;s++){ if(*s=='\\') *o++='\\'; *o++=*s; } *o=0; e.s=cat("\"",b,"\""); e.t='s'; q++; }
  else if(at("true")||at("false")){ int y=at("true"); e.s=CF?(y?"1":"0"):to=='p'?(y?"True":"False"):(y?"true":"false"); e.t='b'; q++; }
  else if(at("(")){ q++; e=orE(); e.s=cat("(",e.s,")"); q++; }
  else if(at("-")){ q++; e=prim(); e.s=cat("-",e.s,""); }
  else { for(int i=ne-1;i>=0;i--) if(ev[i].k=='d'&&!strcmp(ev[i].n,T[q].s)){ e.t=ev[i].t; break; } e.s=(char*)safe(T[q].s); if(!strcmp(T[q].s,"input")){ e.s=CF?"read_int()":to=='v'?"readInt()":to=='p'?"int(input())":to=='j'?"readInt()":"input"; q++; } else { q++; if(at("(")){ q++; char *list=""; while(!at(")")){ Ex a=orE(); list=cat(list,a.s,""); if(at(",")){ q++; list=cat(list,", ",""); } } q++; e.s=cat(e.s,"(",cat(list,")","")); e.t='i'; } else if(at("[")){ q++; Ex ix=orE(); q++; e.s=cat(e.s,to=='v'?"[(int)(":"[",cat(ix.s,to=='v'?")]":"]","")); e.t='i'; } } }
  return e; }
static Ex mul(void){ Ex a=prim(); while(at("*")||at("/")){ const char *o=T[q++].s; Ex b=prim(); int ints=a.t=='i'&&b.t=='i';
    if(*o=='/'&&ints&&(to=='p'||to=='j')) a.s=cat(to=='p'?"idiv(":"Math.trunc(",cat(a.s,to=='p'?", ":" / ",b.s),")"); else a.s=cat(a.s,*o=='*'?" * ":" / ",b.s);
    if(!ints) a.t='f'; } return a; }
static Ex addE(void){ Ex a=mul(); while(at("+")||at("-")){ const char *o=T[q++].s; Ex b=mul(); a.s=cat(a.s,*o=='+'?" + ":" - ",b.s); if(b.t=='f') a.t='f'; } return a; }
static Ex cmpE(void){ Ex a=addE(); if(at("==")||at("!=")||at("<")||at(">")||at("<=")||at(">=")){ const char *o=T[q++].s; Ex b=addE();
    if(a.t=='s'&&to=='v') a.s=cat(*o=='!'?"!":"",a.s,cat(".equals(",b.s,")")); else if(a.t=='s'&&CF) a.s=cat("strcmp(",cat(a.s,", ",b.s),cat(") ",o," 0")); else a.s=cat(a.s,cat(" ",to=='j'&&!strcmp(o,"==")?"===":o," "),b.s); a.t='b'; } return a; }
static Ex notE(void){ if(at(kw[10])){ q++; Ex a=notE(); a.s=cat(to=='p'?"not (":"!(",a.s,")"); return a; } return cmpE(); }
static Ex andE(void){ Ex a=notE(); while(at(kw[8])){ q++; Ex b=notE(); a.s=cat(a.s,to=='p'?" and ":" && ",b.s); } return a; }
static Ex orE(void){ Ex a=andE(); while(at(kw[9])){ q++; Ex b=andE(); a.s=cat(a.s,to=='p'?" or ":" || ",b.s); } return a; }
static void convert(void){
  int d=CF, empty=0, total=ne; const char *semi=to=='p'?"":";";
  if(to=='a') puts("Program");
  if(to=='v'){ puts("public class Main {"); if(usesin) puts("    static java.util.Scanner IN = new java.util.Scanner(System.in);\n    static long readInt() { return IN.nextLong(); }"); }
  if(CF){ if(to=='x') puts("#include <iostream>"); puts("#include <stdio.h>\n#include <string.h>\n"); if(usesin) puts("static long long read_int(void) { long long v = 0; if (scanf(\"%lld\", &v) != 1) v = 0; return v; }\n"); }
  if(to=='j'&&usesin) puts("const IN = require('fs').readFileSync(0, 'utf8').split(/\\s+/).filter(Boolean);\nlet pos = 0;\nconst readInt = () => Number(IN[pos++] || 0);\n");
  if(to=='p') puts("def idiv(a, b):\n    q = abs(a) // abs(b)\n    return q if (a < 0) == (b < 0) else -q\n");
  int infunc=0;
  for(int pass=(CF||to=='v'?0:1);pass<2;pass++){
  if(CF){ d=pass; if(pass) puts("int main(void) {"); }
  if(to=='v'){ d=pass+1; if(pass) puts("    public static void main(String[] args) {"); }
  for(int i=0;i<total;i++){ Ev *v=&ev[i];
    if(v->k=='F') infunc=1; int inside=infunc; if(v->k=='Z') infunc=0; if((CF||to=='v')&&inside!=(pass==0)) continue; Ex e={"",'i'}; if(v->a>=0&&v->k!='F'){ q=v->a; ne=i; e=orE(); ne=total; }
    Ex hi={"",'i'}; if(v->k=='f'){ q++; ne=i; hi=orE(); ne=total; }
    if(v->k=='s'){ q+=2; ne=i; hi=orE(); ne=total; }
    if(to=='a'){ if(v->k=='}'||v->k=='Z'){ d--; continue; } if(v->k=='e'){ printf("%*sElse\n",(d-1)*3+3,""); continue; }
      const char *what=v->k=='d'?"Declare ":v->k=='a'?"Assign ":v->k=='p'?"Print":v->k=='i'?"If":v->k=='w'?"While":v->k=='F'?"Function ":v->k=='R'?"Return":v->k=='C'?"Call":v->k=='r'?"Array ":v->k=='s'?"Set element of ":"For ";
      printf("%*s|- %s%s",d*3,"",what,v->n?v->n:""); if(v->k=='f') printf(" from %s to %s\n",e.s,hi.s); else if(v->k=='s') printf("[%s] = %s\n",e.s,hi.s); else if(v->k=='r') printf("[%s]\n",e.s); else printf("%s%s\n",v->k=='d'||v->k=='a'?" = ":" : ",e.s);
      if(v->k=='i'||v->k=='w'||v->k=='f'||v->k=='F') d++; continue; }
    if(v->k=='}'||v->k=='e'||v->k=='Z'){ if(to=='p'&&empty) printf("%*spass\n",d*4,""); d--; }
    if(!(to=='p'&&(v->k=='}'||v->k=='Z'))) printf("%*s",d*4,"");
    const char *n=v->n?safe(v->n):"";
    if(v->k=='F'){ char *list=""; int first=1; for(q=v->a+1;!at(")");q++){ if(at(",")) continue; list=cat(list,first?"":", ",cat(CF?"long long ":to=='v'?"long ":"",safe(T[q].s),"")); first=0; }
      if(to=='p') printf("def %s(%s):\n",n,list); else if(to=='j') printf("function %s(%s) {\n",n,list); else if(to=='v') printf("static long %s(%s) {\n",n,list); else printf("long long %s(%s) {\n",n,*list?list:"void"); }
    else if(v->k=='R') printf("return %s%s\n",e.s,semi);
    else if(v->k=='C') printf("%s%s\n",e.s,semi);
    else if(v->k=='r'){ if(to=='p') printf("%s = [0] * %s\n",n,T[v->a].s); else if(to=='j') printf("let %s = Array(%s).fill(0);\n",n,T[v->a].s); else if(to=='v') printf("long[] %s = new long[%s];\n",n,T[v->a].s); else printf("long long %s[%s] = {0};\n",n,T[v->a].s); }
    else if(v->k=='s') printf(to=='v'?"%s[(int)(%s)] = %s%s\n":"%s[%s] = %s%s\n",n,e.s,hi.s,semi);
    else if(v->k=='d'&&to=='v') printf("%s %s = %s;\n",v->t=='i'?"long":v->t=='f'?"double":v->t=='s'?"String":"boolean",n,e.s);
    else if(v->k=='d'){ if(to=='p') printf("%s = %s\n",n,e.s); else if(to=='j') printf("let %s = %s;\n",n,e.s);
      else if(v->t=='s') printf("char %s[64]; strcpy(%s, %s);\n",n,n,e.s); else printf("%s %s = %s;\n",v->t=='i'?"long long":v->t=='f'?"double":"int",n,e.s); }
    else if(v->k=='a'){ if(CF&&v->t=='s') printf("strcpy(%s, %s);\n",n,e.s); else printf("%s = %s%s\n",n,e.s,semi); }
    else if(v->k=='p'&&to=='v') printf("System.out.println(%s);\n",e.s);
    else if(v->k=='p'&&to=='x') printf(e.t=='b'?"std::cout << ((%s) ? \"true\" : \"false\") << \"\\n\";\n":"std::cout << (%s) << \"\\n\";\n",e.s);
    else if(v->k=='p'){ if(to=='j') printf("console.log(%s);\n",e.s); else if(to=='p'){ if(e.t=='b') printf("print(\"true\" if %s else \"false\")\n",e.s); else printf("print(%s)\n",e.s); }
      else if(e.t=='s') printf("puts(%s);\n",e.s); else if(e.t=='b') printf("puts((%s) ? \"true\" : \"false\");\n",e.s); else if(e.t=='f') printf("printf(\"%%g\\n\", %s);\n",e.s); else printf("printf(\"%%lld\\n\", (long long)(%s));\n",e.s); }
    else if(v->k=='f'){ if(to=='p') printf("for %s in range(%s, %s + 1):\n",n,e.s,hi.s); else printf("for (%s %s = %s; %s <= %s; %s++) {\n",CF?"long long":to=='v'?"long":"let",n,e.s,n,hi.s,n); }
    else if(v->k=='i'||v->k=='w'){ const char *w=v->k=='i'?"if":"while"; if(to=='p') printf("%s %s:\n",w,e.s); else printf("%s (%s) {\n",w,e.s); }
    else if(v->k=='e') puts(to=='p'?"else:":"} else {");
    else if(to!='p') puts("}");
    empty=v->k=='F'||v->k=='f'||v->k=='i'||v->k=='w'||v->k=='e'; if(empty) d++; }
  }
  if(CF) puts("    return 0;\n}");
  if(to=='v') puts("    }\n}");
}

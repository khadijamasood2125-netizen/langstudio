/* Grammar analysis (FIRST, FOLLOW, LL(1)) and Web Studio compiler */
static const char *G[]={"Program Stmt Program","Program","Stmt type id = Cond","Stmt print Cond","Stmt if Cond Block Else","Stmt while Cond Block","Stmt id = Cond","Else else Block","Else","Block { Program }","Cond And OrT","OrT or And OrT","OrT","And Not AndT","AndT and Not AndT","AndT","Not not Not","Not Cmp","Cmp Expr Rel","Rel relop Expr","Rel","Expr Term ExprT","ExprT + Term ExprT","ExprT - Term ExprT","ExprT","Term Factor TermT","TermT * Factor TermT","TermT / Factor TermT","TermT","Factor num","Factor str","Factor true","Factor false","Factor id","Factor ( Cond )","Factor - Factor"};
#define R (int)(sizeof G/sizeof *G)
static char S[64][16]; static int nS;
static int sid(const char *s){ for(int i=0;i<nS;i++) if(!strcmp(S[i],s)) return i; strcpy(S[nS],s); return nS++; }
static void set(unsigned long long m){ const char *key[]={"type","print","if","else","while","and","or","not"}; int f=1; putchar('[');
  for(int i=0;i<nS;i++) if(m>>i&1){ const char *s=S[i]; for(int k=0;k<8;k++) if(!strcmp(s,key[k])) s=kw[k<5?k:k+3]; if(!f) putchar(','); js(s); f=0; } putchar(']'); }
static void grammar(void){
  int r[40][8],len[40]={0},isn[64]={0},nul[64]={0},ll1=1; unsigned long long F[64]={0},W[64]={0},sel[40];
  for(int i=0;i<R;i++){ char b[80],*t; strcpy(b,G[i]); for(t=strtok(b," ");t;t=strtok(NULL," ")) r[i][len[i]++]=sid(t); isn[r[i][0]]=1; }
  int end=sid("$"); for(int i=0;i<nS;i++) if(!isn[i]) F[i]=1ULL<<i; W[r[0][0]]=1ULL<<end;
  for(int it=0;it<40;it++) for(int i=0;i<R;i++){ int A=r[i][0],j;
    for(j=1;j<len[i];j++){ F[A]|=F[r[i][j]]; if(!nul[r[i][j]]) break; } if(j==len[i]) nul[A]=1;
    unsigned long long trail=W[A];
    for(j=len[i]-1;j>0;j--){ int X=r[i][j]; if(isn[X]) W[X]|=trail; trail=nul[X]?trail|F[X]:F[X]; } }
  for(int i=0;i<R;i++){ int j; sel[i]=0; for(j=1;j<len[i];j++){ sel[i]|=F[r[i][j]]; if(!nul[r[i][j]]) break; } if(j==len[i]) sel[i]|=W[r[i][0]];
    for(int k=0;k<i;k++) if(r[k][0]==r[i][0]&&(sel[k]&sel[i])) ll1=0; }
  printf("{\"ll1\":%s,\"rules\":[",ll1?"true":"false");
  for(int i=0;i<R;i++){ if(i) putchar(','); js(G[i]); }
  printf("],\"sets\":["); int f=1; for(int i=0;i<nS;i++) if(isn[i]){ if(!f) putchar(','); f=0; putchar('['); js(S[i]); putchar(','); set(F[i]); printf(",%s,",nul[i]?"true":"false"); set(W[i]); putchar(']'); } puts("]}");
}
static void h(const char *s){ for(;*s;s++){ if(*s=='<') printf("&lt;"); else if(*s=='>') printf("&gt;"); else if(*s=='&') printf("&amp;"); else if(*s=='"') printf("&quot;"); else putchar(*s);} }
static void web(void){
  char l[400],o[500]; int n=0;
  puts("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><style>body{font-family:system-ui;max-width:720px;margin:auto;padding:32px}nav{border-bottom:2px solid;padding:8px 0}img{max-width:100%}button,input{padding:10px 16px;margin:6px 0}</style>");
  while(fgets(l,sizeof l,stdin)){ if(!strncmp(l,"@syntax",7)){ while(fgets(l,sizeof l,stdin)&&strncmp(l,"@end",4)) addrule(l); continue; }
    n++; if(translate(l,o,1)) snprintf(l,sizeof l,"%s",o); char c[20]="",a[200]="",b[200]="";
    if(sscanf(l,"%19s",c)!=1) continue;
    if(!strcmp(c,"color")){ if(sscanf(l,"%*s %19s %30[#a-zA-Z0-9]",c,a)==2&&(!strcmp(c,"background")||!strcmp(c,"text"))){ printf("<style>body{%s:%s}</style>\n",c[0]=='b'?"background":"color",a); continue; } }
    else if(!strcmp(c,"section")){ puts("<hr>"); continue; }
    else { int q=sscanf(l,"%*s \"%199[^\"]\" \"%199[^\"]\"",a,b); const char *tag=!strcmp(c,"heading")?"h1":!strcmp(c,"text")?"p":!strcmp(c,"button")?"button":!strcmp(c,"nav")?"nav":!strcmp(c,"page")?"title":NULL;
      if(q>0&&tag){ printf("<%s%s>",tag,!strcmp(tag,"button")?" onclick=\"this.textContent='Clicked'\"":""); h(a); printf("</%s>\n",tag); continue; }
      if(q>0&&!strcmp(c,"input")){ printf("<input placeholder=\""); h(a); puts("\"><br>"); continue; }
      if(q>0&&!strcmp(c,"image")&&!strncmp(a,"https://",8)){ printf("<img alt='' src=\""); h(a); puts("\">"); continue; }
      if(q==2&&!strcmp(c,"link")&&(!strncmp(b,"https://",8)||b[0]=='#')){ printf("<a href=\""); h(b); printf("\">"); h(a); puts("</a><br>"); continue; } }
    printf("\nERR Line %d: check this command and its quotes\n",n); return;
  }
}

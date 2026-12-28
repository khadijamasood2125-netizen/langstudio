/* LANGSTUDIO backend in C: serves the UI, runs the engine, stores projects, calls AI through curl */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#ifdef _WIN32
#include <winsock2.h>
#define ENGINE "engine.exe"
#define KEY "%GEMINI_API_KEY%"
#else
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>
#define SOCKET int
#define closesocket close
#define ENGINE "./engine"
#define KEY "$GEMINI_API_KEY"
#endif
static char req[100000], db[2000000];
static void put(SOCKET c,const char *s,int n){ while(n>0){ int k=send(c,s,n,0); if(k<=0) return; s+=k; n-=k; } }
static void reply(SOCKET c,const char *type,const char *body,int n){ char h[200]; sprintf(h,"HTTP/1.1 200 OK\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %d\r\nConnection: close\r\n\r\n",type,n); put(c,h,strlen(h)); put(c,body,n); }
static int slurp(const char *f,char *b,int max){ FILE *x=fopen(f,"rb"); int n=0; if(x){ n=fread(b,1,max-1,x); fclose(x);} b[n]=0; return n; }
static void file(SOCKET c,const char *f,const char *type){ int n=slurp(f,db,sizeof db); reply(c,type,db,n); }
static void jesc(FILE *f,const char *s){ for(;*s;s++){ unsigned char ch=*s; if(ch=='"'||ch=='\\') fprintf(f,"\\%c",ch); else if(ch<32) fprintf(f,"\\u%04x",ch); else fputc(ch,f); } }
static void store(const char *name,const char *rec){ /* remove old record, then append rec (NULL = delete) */
  slurp("projects.dat",db,sizeof db); FILE *f=fopen("projects.tmp","wb"); if(!f) return; size_t L=strlen(name);
  for(char *p=db,*e;(e=strchr(p,30));p=e+1) if(!(!strncmp(p,name,L)&&p[L]==31)) fwrite(p,1,e-p+1,f);
  if(rec) fprintf(f,"%s\x1e",rec); fclose(f); remove("projects.dat"); rename("projects.tmp","projects.dat"); }
/* serves a saved project file at /site/<path>, sandboxed so it cannot touch the studio */
static void site(SOCKET c,const char *path){
  slurp("projects.dat",db,sizeof db); size_t L=strlen(path); const char *ext=strrchr(path,'.');
  const char *type=ext&&!strcmp(ext,".css")?"text/css":ext&&!strcmp(ext,".js")?"text/javascript":"text/html";
  for(char *p=db,*e;(e=strchr(p,30));p=e+1){ if(strncmp(p,path,L)||p[L]!=31) continue;
    char *code=strchr(p+L+1,31); if(!code||code>e) break; code++; char *end=strchr(code,31); if(!end||end>e) end=e;
    char h[300]; sprintf(h,"HTTP/1.1 200 OK\r\nContent-Type: %s; charset=utf-8\r\nContent-Security-Policy: sandbox allow-scripts allow-forms allow-popups\r\nContent-Length: %d\r\nConnection: close\r\n\r\n",type,(int)(end-code));
    put(c,h,strlen(h)); put(c,code,end-code); return; }
  reply(c,"text/html","File not found",14); }
static void api(SOCKET c,const char *url,char *body){
  char *v[6]={"","","","","",""},*p=body; for(int i=0;i<6&&p;i++){ v[i]=p; p=strchr(p,31); if(p) *p++=0; }
  for(char *k=v[0];*k;k++) if(!isalnum((unsigned char)*k)&&*k!='_'&&*k!=',') return; /* keywords go on a command line */
  if(!strcmp(url,"/api/save")||!strcmp(url,"/api/delete")){
    static char rec[90000]; snprintf(rec,sizeof rec,"%s\x1f%s\x1f%s\x1f%s",v[1],v[0],v[2],v[3]);
    store(v[1],url[5]=='s'?rec:NULL); reply(c,"application/json","{\"ok\":true}",11); return; }
  const char *mode=!strcmp(url,"/api/web")?"web":!strcmp(url,"/api/grammar")?"grammar":!strcmp(url,"/api/run")?"":!strcmp(url,"/api/to/c")?"c":!strcmp(url,"/api/to/py")?"py":!strcmp(url,"/api/to/js")?"js":!strcmp(url,"/api/to/cpp")?"x":!strcmp(url,"/api/to/java")?"v":!strcmp(url,"/api/to/ast")?"ast":NULL;
  if(!mode||strlen(v[0])>600) return;
  FILE *f=fopen("in.tmp","wb"); if(!f) return; fputs(v[2],f); fclose(f);
  char cmd[900]; sprintf(cmd,ENGINE " \"%s\" %s < in.tmp > out.tmp",v[0],mode); remove("out.tmp"); system(cmd);
  file(c,"out.tmp",*mode&&*mode!='g'?"text/plain":"application/json");
}
int main(void){

#ifdef _WIN32
  WSADATA w; WSAStartup(MAKEWORD(2,2),&w); DWORD wait=1000;
#else
  signal(SIGPIPE,SIG_IGN); struct timeval wait={1,0};
#endif
  SOCKET s=socket(AF_INET,SOCK_STREAM,0); struct sockaddr_in a={0}; a.sin_family=AF_INET; a.sin_port=htons(3000); a.sin_addr.s_addr=inet_addr("127.0.0.1");
#ifndef _WIN32
  int re=1; setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&re,sizeof re);
#endif
  if(bind(s,(struct sockaddr*)&a,sizeof a)||listen(s,16)){ puts("Port 3000 is busy. Close the old server first."); return 1; }
  puts("LANGSTUDIO running: http://localhost:3000"); fflush(stdout);
  for(;;){ SOCKET c=accept(s,0,0); setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,(const char*)&wait,sizeof wait);
    int n=0,k,need=-1; char *body=NULL;
    while(n<(int)sizeof req-1&&(k=recv(c,req+n,sizeof req-1-n,0))>0){ n+=k; req[n]=0;
      if(!body&&(body=strstr(req,"\r\n\r\n"))){ body+=4; char *l=strstr(req,"Content-Length:"); if(!l) l=strstr(req,"content-length:"); need=l?atoi(l+15):0; }
      if(body&&n-(body-req)>=need) break; }
    char method[8]="",url[64]="";
    if(body&&sscanf(req,"%7s %63s",method,url)==2&&(strstr(req,"Host: localhost:3000")||strstr(req,"Host: 127.0.0.1:3000"))){
      if(!strcmp(method,"GET")&&!strcmp(url,"/")) file(c,"frontend/index.html","text/html");
      else if(!strcmp(method,"GET")&&!strcmp(url,"/style.css")) file(c,"frontend/css/style.css","text/css");
      else if(!strcmp(method,"GET")&&!strcmp(url,"/app.js")) file(c,"frontend/js/app.js","text/javascript");
      else if(!strcmp(method,"GET")&&!strcmp(url,"/lingo.svg")) file(c,"frontend/img/lingo.svg","image/svg+xml");
      else if(!strcmp(method,"GET")&&!strcmp(url,"/silk.jpg")) file(c,"frontend/img/silk.jpg","image/jpeg");
      else if(!strcmp(method,"GET")&&!strcmp(url,"/hero.svg")) file(c,"frontend/img/hero.svg","image/svg+xml");
      else if(!strcmp(method,"GET")&&!strncmp(url,"/site/",6)) site(c,url+6);
      else if(!strcmp(method,"GET")&&!strcmp(url,"/api/projects")) file(c,"projects.dat","text/plain");
      else if(!strcmp(method,"POST")&&strstr(req,"X-LS: 1")){
        api(c,url,body);
      }
    }
    closesocket(c);
  }
}

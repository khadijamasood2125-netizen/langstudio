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
#include <pthread.h>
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
static void api(SOCKET c,const char *url,char *body){
  char *v[6]={"","","","","",""},*p=body; for(int i=0;i<6&&p;i++){ v[i]=p; p=strchr(p,31); if(p) *p++=0; }
  for(char *k=v[0];*k;k++) if(!isalnum((unsigned char)*k)&&*k!='_'&&*k!=',') return; /* keywords go on a command line */
  if(!strcmp(url,"/api/save")||!strcmp(url,"/api/delete")){
    static char rec[90000]; snprintf(rec,sizeof rec,"%s\x1f%s\x1f%s\x1f%s",v[1],v[0],v[2],v[3]);
    store(v[1],url[5]=='s'?rec:NULL); reply(c,"application/json","{\"ok\":true}",11); return; }
  if(!strcmp(url,"/api/ai")){
    if(!getenv("GEMINI_API_KEY")){ reply(c,"application/json","{\"nokey\":true}",14); return; }
    FILE *f=fopen("ai.json","wb"); if(!f) return;
    fprintf(f,"{\"system_instruction\":{\"parts\":[{\"text\":\"You help with LANGSTUDIO code: no semicolons, blocks use braces. Keywords in order (int,print,if,else,while,float,string,bool,and,or,not): ");
    jesc(f,v[0]); fprintf(f,"\"}]},\"contents\":[{\"parts\":[{\"text\":\""); jesc(f,v[4]); jesc(f,"\nError: "); jesc(f,v[5]); jesc(f,"\nCode:\n"); jesc(f,v[2]); fprintf(f,"\"}]}],\"generationConfig\":{\"maxOutputTokens\":1500,\"thinkingConfig\":{\"thinkingLevel\":\"MINIMAL\"}}}"); fclose(f);
    remove("ai.out");
    system("curl -s -m 20 https://generativelanguage.googleapis.com/v1beta/models/gemini-3.5-flash-lite:generateContent -H \"content-type: application/json\" -H \"x-goog-api-key: " KEY "\" --data-binary @ai.json -o ai.out");
    static char ab[60000]; if(!slurp("ai.out",ab,sizeof ab)) strcpy(ab,"{\"error\":{\"message\":\"No internet or the request timed out. Try again.\"}}");
    reply(c,"application/json",ab,strlen(ab)); return; }
  const char *mode=!strcmp(url,"/api/web")?"web":!strcmp(url,"/api/grammar")?"grammar":!strcmp(url,"/api/run")?"":NULL;
  if(!mode||strlen(v[0])>600) return;
  FILE *f=fopen("in.tmp","wb"); if(!f) return; fputs(v[2],f); fclose(f);
  char cmd[900]; sprintf(cmd,ENGINE " \"%s\" %s < in.tmp > out.tmp",v[0],mode); remove("out.tmp"); system(cmd);
  file(c,"out.tmp",*mode=='w'?"text/plain":"application/json");
}
/* AI runs on its own thread so Build and Run never wait for it */
typedef struct { SOCKET c; char *body; } Job; static volatile int busy;
static void aijob(Job *j){ api(j->c,"/api/ai",j->body); closesocket(j->c); free(j->body); free(j); busy=0; }
#ifdef _WIN32
static DWORD WINAPI aithread(LPVOID p){ aijob(p); return 0; }
#else
static void *aithread(void *p){ aijob(p); return 0; }
#endif
static void loadkey(void){ /* optional: paste the key into gemini.key */
  static char env[260]="GEMINI_API_KEY="; char b[200]; int n=15;
  if(getenv("GEMINI_API_KEY")||!slurp("gemini.key",b,sizeof b)) return;
  for(char *p=b;*p;p++) if(isalnum((unsigned char)*p)||*p=='_'||*p=='-'||*p=='.') env[n++]=*p;
  env[n]=0; if(n>15) putenv(env); }
int main(void){
  loadkey();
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
      if(!strcmp(method,"GET")&&!strcmp(url,"/")) file(c,"public/index.html","text/html");
      else if(!strcmp(method,"GET")&&!strcmp(url,"/api/projects")) file(c,"projects.dat","text/plain");
      else if(!strcmp(method,"POST")&&strstr(req,"X-LS: 1")){
        if(strcmp(url,"/api/ai")) api(c,url,body);
        else if(busy) reply(c,"application/json","{\"error\":{\"message\":\"AI is still answering the last question.\"}}",(int)strlen("{\"error\":{\"message\":\"AI is still answering the last question.\"}}"));
        else { Job *j=malloc(sizeof *j); j->c=c; j->body=strdup(body); busy=1;
#ifdef _WIN32
          CloseHandle(CreateThread(0,0,aithread,j,0,0));
#else
          pthread_t t; pthread_create(&t,0,aithread,j); pthread_detach(t);
#endif
          continue; }
      }
    }
    closesocket(c);
  }
}

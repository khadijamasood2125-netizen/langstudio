/* User-defined syntax: each rule is a line template such as  agar {cond} to
   Matching lines are translated to the core form, one for one, so error line numbers stay correct. */
static char rn[16][12], rt[16][100]; static int nr;
static void addrule(char *l){ char *e=strchr(l,'='); l[strcspn(l,"\r\n")]=0; if(e&&nr<16){ *e=0; snprintf(rn[nr],12,"%s",l); snprintf(rt[nr++],100,"%s",e+1); } }
static int word(int c){ return isalnum(c)||c=='_'; }
static int slot(const char *t,int *len){ static const char *s[]={"{type}","{name}","{value}","{cond}"}; for(int i=0;i<4;i++) if(!strncmp(t,s[i],strlen(s[i]))){ *len=strlen(s[i]); return i; } return -1; }
static const char *sp(const char *s){ while(isspace((unsigned char)*s)) s++; return s; }
static int match(const char *t,const char *l,char cap[4][200]){
  int n,k,q; char lit[100];
  for(;;){ t=sp(t); l=sp(l); if(!*t) return !*l;
    if((k=slot(t,&n))<0){ if(*t!=*l) return 0; if(word((unsigned char)*t)&&!word((unsigned char)t[1])&&word((unsigned char)l[1])) return 0; t++; l++; continue; }
    t=sp(t+n); int m=0,x; while(t[m]&&slot(t+m,&x)<0&&m<99){ lit[m]=t[m]; m++; } int last=!t[m]; while(m&&isspace((unsigned char)lit[m-1])) m--; lit[m]=0;
    const char *end=NULL,*stop=l+strlen(l); while(stop>l&&isspace((unsigned char)stop[-1])) stop--;
    if(!m){ if(last) end=stop; else { end=l; while(word((unsigned char)*end)) end++; } }
    else if(last){ if(stop-l>=m&&!strncmp(stop-m,lit,m)) end=stop-m; }
    else for(q=0,x=0;l+x<stop;x++){ if(l[x]=='"') q=!q; else if(!q&&!strncmp(l+x,lit,m)&&(!word((unsigned char)lit[0])||(x&&!word((unsigned char)l[x-1])))){ end=l+x; break; } }
    if(!end) return 0; while(end>l&&isspace((unsigned char)end[-1])) end--; if(end<=l||end-l>190) return 0;
    snprintf(cap[k],200,"%.*s",(int)(end-l),l); l=end; }
}
/* returns 1 and writes the core statement, or 0 when no rule fits */
static int translate(const char *line,char *o,int web){
  static const char *order[]={"end","else","if","loop","print","declare","assign","title","heading","text","button","input"};
  for(int j=web?7:0;j<(web?12:7);j++) for(int i=0;i<nr;i++){ if(strcmp(rn[i],order[j])) continue;
    char c[4][200]={"","","",""}; if(!match(rt[i],line,c)) continue;
    if(j==0) strcpy(o,"}"); else if(j==1) sprintf(o,"} %s {",kw[3]); else if(j==2) sprintf(o,"%s %s {",kw[2],c[3]);
    else if(j==3) sprintf(o,"%s %s {",kw[4],c[3]); else if(j==4) sprintf(o,"%s %s",kw[1],c[2]);
    else if(j==5){ if(strcmp(c[0],kw[0])&&strcmp(c[0],kw[5])&&strcmp(c[0],kw[6])&&strcmp(c[0],kw[7])) continue; sprintf(o,"%s %s = %s",c[0],c[1],c[2]); }
    else if(j==6) sprintf(o,"%s = %s",c[1],c[2]); else sprintf(o,"%s %s",j==7?"page":order[j],c[2]);
    return 1; }
  return 0;
}

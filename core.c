typedef unsigned int u32; typedef unsigned char u8; typedef unsigned long long u64;
#define IN 262144u
#define NSHORT 18278u
static u64 load64(u8*p){ u64 v; __builtin_memcpy(&v,p,8); return v; }
static u32 mix(u32 h){ h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16; return h|1u; }
static int lexcmp(u8*a,u32 la,u8*b,u32 lb){
  u32 m=la<lb?la:lb,q=0;
  while(q<m){ u32 r=m-q; u64 x=load64(a+q),y=load64(b+q);
    if(r<8){ u64 mk=(1ull<<(r*8))-1; x&=mk; y&=mk; }
    x=__builtin_bswap64(x); y=__builtin_bswap64(y);
    if(x!=y) return x<y?-1:1;
    q+=8; }
  return la<lb?-1:(la>lb?1:0);
}
// K[j]: len<=8 exact masked chunk; len>8 (hash<<32)|offset. 0=empty.
// CNT/LEN per slot. D: distinct slots. Scratch after D: sc,soff,touch.
__attribute__((export_name("run"))) int run(u32 n,u32 cap){
  u8*b=(u8*)IN;
  u32 mask=cap-1, limit=cap-(cap>>3);
  u32 base=(IN+n+16)&~15u;
  u64*K=(u64*)base;
  u32*CNT=(u32*)(base+cap*8);
  u32*LEN=(u32*)(base+cap*12);
  u32*D=(u32*)(base+cap*16);
  u32*sc=(u32*)(base+cap*20);
  u32*soff=sc+NSHORT;
  u32*touch=soff+NSHORT;
  u32 nt=0, nd=0, i=0;
  while(i<n){
    if(b[i]<97){
      if(b[i+1]>=97){ i++; }
      else { u64 w=load64(b+i); u64 lm=(w+0x1f1f1f1f1f1f1f1full)&0x8080808080808080ull;
        i+=lm?((u32)__builtin_ctzll(lm)>>3):8; if(i>n)i=n; }
      continue; }
    u32 s=i;
    // short-word fast path
    if(b[s+1]<97){ u32 q=b[s]-97; if(!sc[q]){touch[nt++]=q;soff[q]=s;} sc[q]++; i=s+1; continue; }
    if(b[s+2]<97){ u32 q=26+(b[s]-97)*26+(b[s+1]-97); if(!sc[q]){touch[nt++]=q;soff[q]=s;} sc[q]++; i=s+2; continue; }
    if(b[s+3]<97){ u32 q=702+((b[s]-97)*26+(b[s+1]-97))*26+(b[s+2]-97); if(!sc[q]){touch[nt++]=q;soff[q]=s;} sc[q]++; i=s+3; continue; }
    u64 x=load64(b+i);
    u64 t=(x-0x6161616161616161ull)&~x&0x8080808080808080ull;
    u32 l; u64 chunk=0; u32 h;
    if(t){
      l=(u32)__builtin_ctzll(t)>>3; i+=l;
      chunk=x&((1ull<<(l*8))-1);
      if(l<=3){
        u32 a=b[s]-97,q;
        if(l==1)q=a; else if(l==2)q=26+a*26+(b[s+1]-97);
        else q=702+(a*26+(b[s+1]-97))*26+(b[s+2]-97);
        if(!sc[q]){ touch[nt++]=q; soff[q]=s; }
        sc[q]++; continue;
      }
      h=mix((u32)chunk^(u32)(chunk>>32)^(l*0x9e3779b1u));
    }else{
      chunk=x; u32 acc=(u32)x^(u32)(x>>32);
      i+=8;
      for(;;){
        x=load64(b+i);
        t=(x-0x6161616161616161ull)&~x&0x8080808080808080ull;
        if(t){ u32 r=(u32)__builtin_ctzll(t)>>3; i+=r;
          u64 last=r?(x&((1ull<<(r*8))-1)):0;
          acc=acc*16777619u^((u32)last^(u32)(last>>32));
          break; }
        acc=acc*16777619u^((u32)x^(u32)(x>>32));
        i+=8;
      }
      l=i-s;
      h=mix(acc^(l*0x9e3779b1u));
    }
    u64 key=l<=8?chunk:(((u64)h<<32)|s);
    u32 j=(h^(h>>16))&mask;
    for(;;){
      u64 kk=K[j];
      if(!kk){
        if(nd>=limit) return -1;
        K[j]=key; CNT[j]=1; LEN[j]=l; D[nd++]=j; break;
      }
      if(l<=8){ if(kk==chunk){ CNT[j]++; break; } }
      else if((u32)(kk>>32)==h && LEN[j]==l){
        u8*f=b+(u32)kk; int eq=1;
        for(u32 q=0;q<l;q+=8){ u32 r=l-q; u64 mk=r<8?((1ull<<(r*8))-1):~0ull;
          if((load64(f+q)&mk)!=(load64(b+s+q)&mk)){ eq=0; break; } }
        if(eq){ CNT[j]++; break; }
      }
      j=(j+1)&mask;
    }
  }
  for(u32 t2=0;t2<nt;t2++){
    u32 q=touch[t2]; u32 s=soff[q];
    u32 l=q<26?1:(q<702?2:3);
    u64 chunk=load64(b+s)&((1ull<<(l*8))-1);
    u32 h=mix((u32)chunk^(u32)(chunk>>32)^(l*0x9e3779b1u));
    u32 j=(h^(h>>16))&mask;
    while(K[j]) j=(j+1)&mask;
    if(nd>=limit) return -1;
    K[j]=chunk; CNT[j]=sc[q]; LEN[j]=l; D[nd++]=j;
  }
  u8*tptr[10]; u8 tbuf[10][8]; u8 cand[8];
  u32 tlen[10],tcnt[10]; u32 m=0;
  for(u32 t2=0;t2<nd;t2++){
    u32 j=D[t2]; u32 cnt=CNT[j]; u32 l=LEN[j];
    if(m==10 && cnt<tcnt[9]) continue;
    u8*cptr;
    if(l<=8){ u64 kk=K[j]; __builtin_memcpy(cand,&kk,8); cptr=cand; }
    else cptr=b+(u32)K[j];
    if(m==10 && cnt==tcnt[9] && lexcmp(cptr,l,tptr[9],tlen[9])>=0) continue;
    u32 pos=m<10?m:9;
    while(pos>0){ u32 pc=tcnt[pos-1];
      if(pc>cnt) break;
      if(pc==cnt && lexcmp(tptr[pos-1],tlen[pos-1],cptr,l)<0) break;
      tptr[pos]=tptr[pos-1]; __builtin_memcpy(tbuf[pos],tbuf[pos-1],8);
      if(tptr[pos]==tbuf[pos-1]) tptr[pos]=tbuf[pos];
      tlen[pos]=tlen[pos-1]; tcnt[pos]=pc; pos--; }
    if(l<=8){ __builtin_memcpy(tbuf[pos],cand,8); tptr[pos]=tbuf[pos]; }
    else tptr[pos]=cptr;
    tlen[pos]=l; tcnt[pos]=cnt; if(m<10)m++;
  }
  u8*o=(u8*)(base+cap*20+219336u); u32 p=0;
  for(u32 t2=0;t2<m;t2++){
    __builtin_memcpy(o+p,tptr[t2],tlen[t2]); p+=tlen[t2];
    o[p++]=' ';
    u32 cnt=tcnt[t2]; char dig[12]; int dn=0;
    if(!cnt) dig[dn++]='0';
    while(cnt){ dig[dn++]='0'+(int)(cnt%10); cnt/=10; }
    while(dn) o[p++]=dig[--dn];
    o[p++]='\n';
  }
  return (int)p;
}

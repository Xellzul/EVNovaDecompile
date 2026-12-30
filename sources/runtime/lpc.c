// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* libvorbis 1.0rc3 lib/lpc.c, (C) COPYRIGHT 1994-2001 by the XIPHOPHORUS Company; licence in codec.h.
   BurgerLib's copy (FastMemSet); altered: comments removed. The linker drops vorbis_lpc_predict */

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "os.h"
#include "smallft.h"
#include "lpc.h"
#include "scales.h"
#include "misc.h"

// FUNCTION: EVNOVA 0x0054c530
float vorbis_lpc_from_data(float *data,float *lpc,int n,int m){
  float *aut=(float *)alloca(sizeof(*aut)*(m+1));
  float error;
  int i,j;

  j=m+1;
  while(j--){
    double d=0;
    for(i=j;i<n;i++)d+=data[i]*data[i-j];
    aut[j]=d;
  }

  error=aut[0];

  for(i=0;i<m;i++){
    float r= -aut[i+1];

    if(error==0){
      FastMemSet(lpc,0,m*sizeof(*lpc));
      return 0;
    }

    for(j=0;j<i;j++)r-=lpc[j]*aut[i-j];
    r/=error;

    lpc[i]=r;
    for(j=0;j<i/2;j++){
      float tmp=lpc[j];
      lpc[j]+=r*lpc[i-1-j];
      lpc[i-1-j]+=r*tmp;
    }
    if(i%2)lpc[j]+=lpc[j]*r;

    error*=1.f-r*r;
  }

  return error;
}

// FUNCTION: EVNOVA 0x0054c9e0
float vorbis_lpc_from_curve(float *curve,float *lpc,lpc_lookup *l){
  int n=l->ln;
  int m=l->m;
  float *work=(float *)alloca(sizeof(*work)*(n+n));
  float fscale=.5f/n;
  int i,j;

  for(i=0;i<n;i++){
    work[i*2]=curve[i]*fscale;
    work[i*2+1]=0;
  }
  work[n*2-1]=curve[n-1]*fscale;

  n*=2;
  drft_backward(&l->fft,work);

  for(i=0,j=n/2;i<n/2;){
    float temp=work[i];
    work[i++]=work[j];
    work[j++]=temp;
  }

  return(vorbis_lpc_from_data(work,lpc,n,m));
}

// FUNCTION: EVNOVA 0x0054cc10
void lpc_init(lpc_lookup *l,int32_t mapped, int m){
  FastMemSet(l,0,sizeof(*l));

  l->ln=mapped;
  l->m=m;

  drft_init(&l->fft,mapped*2);
}

// FUNCTION: EVNOVA 0x0054cc60
void lpc_clear(lpc_lookup *l){
  if(l){
    drft_clear(&l->fft);
  }
}

void vorbis_lpc_predict(float *coeff,float *prime,int m,
                     float *data,int32_t n){
  int32_t i,j,o,p;
  float y;
  float *work=(float *)alloca(sizeof(*work)*(m+n));

  if(!prime)
    for(i=0;i<m;i++)
      work[i]=0.f;
  else
    for(i=0;i<m;i++)
      work[i]=prime[i];

  for(i=0;i<n;i++){
    y=0;
    o=i;
    p=m;
    for(j=0;j<m;j++)
      y-=work[o++]*coeff[--p];

    data[i]=work[o]=y;
  }
}

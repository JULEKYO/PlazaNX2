/* SPDX-License-Identifier: ISC */
/* Host-only visual fixture. Values are synthetic, NOT hardware observations. */
#include "controller_status_view.h"
#include "raster.h"
#include <stdio.h>
#include <stdlib.h>
#include <switch.h>
int main(int argc,char**argv){
 if(argc!=2)return 2;
 const int w=1280,h=720;
 unsigned char*rgba=malloc((size_t)w*h*4);PlzRaster r;
 if(!rgba||!plz_raster_init(&r,rgba,(size_t)w*4,w,h))return 1;
 PlzPaint p=plz_raster_paint(&r);PlzControllerStatusView v={0};PlzControllerStatus s={.available=true,.polled=true};
 s.slot[0]=(PlzControllerSlot){.state=PLZ_CTRL_CONNECTED,.style=PLZ_CTRL_FULL,.wired=true,.main={true,false,3}};
 s.slot[1]=(PlzControllerSlot){.state=PLZ_CTRL_CONNECTED,.style=PLZ_CTRL_DUAL,.left_connected=true,.right_connected=true,.left={true,true,2},.right={true,false,4}};
 for(unsigned phase=0;phase<2;phase++){
  if(phase){v.testing=true;v.input=(PlzControllerInput){.available=true,.left_known=true,.right_known=true,.style=PLZ_CTRL_FULL,.sample_number=42,.buttons=HidNpadButton_A|HidNpadButton_B|HidNpadButton_L,.lx=-12000,.ly=5000,.rx=300,.ry=22000};}
  plz_controller_view_paint(&v,&s,&p,PLZ_SWITCH_2,NULL);
  char path[512];int n=snprintf(path,sizeof path,"%s/controller-%s.ppm",argv[1],phase?"test":"roster");if(n<1||(size_t)n>=sizeof path)return 1;
  FILE*f=fopen(path,"wb");if(!f)return 1;
  fprintf(f,"P6\n%d %d\n255\n",w,h);for(size_t i=0;i<(size_t)w*h;i++)if(fwrite(rgba+i*4,1,3,f)!=3)return 1;
  if(fclose(f))return 1;
 }
 free(rgba);return 0;
}

// Bounded native particles: three marks per moving player, no persistent allocations.
static void cosmeticTrailDraw(int id,float x,float y,float vx,float vy,float time){
 if(id<0||id>=NTRAIL)return;const auto& t=COS_TRAILS[id];unsigned hash=WeeklyRules::hash(t.shape);
 for(int k=0;k<3;k++){float age=fmodf(time*2.5f+k*.33f,1.f),xx=x-vx*(.08f+k*.06f),yy=y-vy*(.08f+k*.06f)+sinf(time*3+k)*3;u32 col=rgbA(t.colors[(k+int(time*3))%5],unsigned(190*(1-age)));float size=2+2*(1-age);
  if(!strcmp(t.shape,"paw")||!strcmp(t.shape,"sleigh")){circle(xx,yy,size,col,.42f);for(int j=0;j<3;j++)circle(xx-3+j*3,yy-5,size*.45f,col,.42f);}
  else if(!strcmp(t.shape,"note")){circle(xx,yy,size,col,.42f);quadLine(xx+size,yy,xx+size,yy-9,1.5f,col,.42f);quadLine(xx+size,yy-9,xx+size+5,yy-7,1.5f,col,.42f);}
  else if(!strcmp(t.shape,"heart")){circle(xx-2,yy-2,size,col,.42f);circle(xx+2,yy-2,size,col,.42f);quadLine(xx-4,yy,xx,yy+5,3,col,.42f);quadLine(xx+4,yy,xx,yy+5,3,col,.42f);}
  else if(!strcmp(t.shape,"rain")||!strcmp(t.shape,"wind")||!strcmp(t.shape,"arrow"))quadLine(xx-3,yy+4,xx+3,yy-4,2,col,.42f);
  else if(!strcmp(t.shape,"bubble")||!strcmp(t.shape,"ball")||!strcmp(t.shape,"moon")||!strcmp(t.shape,"coin"))ringDraw(xx,yy,size+1,1,col,.42f);
  else{int points=3+hash%5;float spin=time*(hash&1?1:-1);for(int j=0;j<points;j++){float a=spin+j*6.283185f/points,b=spin+(j+1)*6.283185f/points;quadLine(xx+cosf(a)*size,yy+sinf(a)*size,xx+cosf(b)*size,yy+sinf(b)*size,1.5f,col,.42f);}}
 }
}

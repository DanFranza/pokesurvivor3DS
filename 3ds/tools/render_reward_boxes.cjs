// Render the public PokéSurvivor box art using a minimal pixel canvas.
// Source: official served renderer, snapshot 2026-12-18; see CREDITS.md.
const fs=require('node:fs'),vm=require('node:vm');
class Canvas{
 constructor(){this.w=0;this.h=0;this.data=new Uint8Array(0);this.ctx=new Context(this);}
 set width(n){this.w=n;this.reset();}get width(){return this.w;}
 set height(n){this.h=n;this.reset();}get height(){return this.h;}
 reset(){this.data=new Uint8Array(this.w*this.h*4);}getContext(){return this.ctx;}
}
function rgba(c){if(c[0]==='#'){let h=c.slice(1);if(h.length===3)h=[...h].map(x=>x+x).join('');return [parseInt(h.slice(0,2),16),parseInt(h.slice(2,4),16),parseInt(h.slice(4,6),16),255];}let n=c.match(/[\d.]+/g).map(Number);return [n[0],n[1],n[2],Math.round(255*(n[3]??1))];}
class Context{
 constructor(canvas){this.c=canvas;this.fillStyle='#000000';this.globalAlpha=1;this.globalCompositeOperation='source-over';}
 pixel(x,y,p){x=Math.floor(x);y=Math.floor(y);if(x<0||y<0||x>=this.c.w||y>=this.c.h)return;let i=(y*this.c.w+x)*4,a=p[3]/255*this.globalAlpha;if(this.globalCompositeOperation==='source-in'){a*=this.c.data[i+3]/255;this.c.data.set([p[0],p[1],p[2],Math.round(a*255)],i);return;}let old=this.c.data[i+3]/255,out=a+old*(1-a);if(!out)return;for(let j=0;j<3;j++)this.c.data[i+j]=Math.round((p[j]*a+this.c.data[i+j]*old*(1-a))/out);this.c.data[i+3]=Math.round(255*out);}
 fillRect(x,y,w,h){const p=rgba(this.fillStyle);for(let yy=Math.floor(y);yy<y+h;yy++)for(let xx=Math.floor(x);xx<x+w;xx++)this.pixel(xx,yy,p);}
 drawImage(img,...args){let sx=0,sy=0,sw=img.width,sh=img.height,dx,dy,dw=sw,dh=sh;if(args.length===2)[dx,dy]=args;else if(args.length===8)[sx,sy,sw,sh,dx,dy,dw,dh]=args;else throw Error('Unsupported drawImage');for(let y=0;y<dh;y++)for(let x=0;x<dw;x++){let xx=sx+Math.floor(x*sw/dw),yy=sy+Math.floor(y*sh/dh),i=(yy*img.width+xx)*4;this.pixel(dx+x,dy+y,img.data.slice(i,i+4));}}
 getImageData(){return {data:this.c.data};}
}
const b={},sandbox={b,es:()=>'',a0d:()=>'',document:{createElement:()=>new Canvas()}};
vm.runInNewContext(fs.readFileSync(__dirname+'/reward_box_art.js','utf8'),sandbox,{timeout:2000});
const result=[];for(let r=1;r<=5;r++){let c=b._2f0580c.compose(r,false);result.push({rarity:r,width:c.width,height:c.height,pixels:Array.from(c.data)});}
process.stdout.write(JSON.stringify(result));

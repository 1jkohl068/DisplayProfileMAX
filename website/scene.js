const canvas=document.querySelector('#scene'),ctx=canvas.getContext('2d');
const buttons=[...document.querySelectorAll('button')];
let mode=0;
function draw(){
 const H=180,W=2*Math.round(90*canvas.clientWidth/canvas.clientHeight);
 canvas.width=W;canvas.height=H;
 let seed=6378;
 function rand(){seed=seed*16807%2147483647;return seed/2147483647}
 const r=(x,y,w,h,c)=>{ctx.fillStyle=c;ctx.fillRect(Math.round(x),Math.round(y),Math.round(w),Math.round(h))};
 function disk(x,y,a,c){for(let j=-a;j<=a;j++){let b=Math.round(Math.sqrt(a*a-j*j));r(x-b,y+j,b*2+1,1,c)}}
 function grad(y,h,a,b){let g=ctx.createLinearGradient(0,y,0,y+h);g.addColorStop(0,a);g.addColorStop(1,b);return g}
 function pine(x,y,h,c){
   r(x,y-h,1,h,c);
   for(let j=2;j<h*.94;j++){
    let w=Math.floor((.11+.08*(j%(Math.floor(h/6)+1))/(h/6))*j);
    r(x-w,y-h+j,w*2+1,1,c);
    if(rand()>.46)r(x-w-1,y-h+j+1,2*w+3,1,c);
   }
 }
 function cloud(x,y,s){
  const c='#ffffffc9';
  ctx.save();ctx.translate(x,y);ctx.scale(s,s);
  for(const [dx,dy,w] of [[0,0,64],[7,-2,43],[11,-4,29],[18,-7,20],[22,-9,12],[41,-3,5],[50,-1,6],[-10,3,22],[50,3,23],[16,3,14]])r(dx,dy,w,dy<0?-dy:1,c);
  ctx.restore();
 }
 r(0,24,W,135,grad(24,134,'#ffe9a900','#ffedbd'));
 cloud(Math.round(W*.09),23,1);cloud(Math.round(W*.75),35,1);cloud(-20,55,1);cloud(W-51,12,1);
 cloud(Math.round(W*.25),58,1);cloud(Math.round(W*.65),67,1);
 const sun=Math.round(W*.73);
 disk(sun,76,22,'#fff9cd');disk(sun,76,18,'#ffdb89');
 function birds(x,y){for(let [dx,dy] of [[0,0],[10,-5],[19,2]]){r(x+dx,y+dy,2,1,'#41776a');r(x+dx+2,y+dy+1,1,1,'#41776a');r(x+dx+3,y+dy,2,1,'#41776a')}}
 birds(Math.floor(W*.22),39);birds(Math.floor(W*.82),58);
 const colors=['#b5dccc','#92cbb9','#69b3a1','#48968a','#286f67','#18504c'];
 for(let k=0;k<6;k++){
   let walk=0;
   for(let i=0;i<W;i++){
     let edge=Math.abs(i*2/W-1);
     walk=walk*.96+rand()*2-1;
     let y=Math.round(100+k*13-53*edge+Math.sin(i*.047+k*8)*8+Math.sin(i*.105+k*3)*3+walk);
     r(i,y,1,180-y,colors[k]);
     if(k>0&&rand()<.34)pine(i,y+3,Math.floor(rand()*k*3+4),colors[k]);
   }
 }
 for(let side=0;side<2;side++){
  ctx.save(); if(side){ctx.translate(W,0);ctx.scale(-1,1)}
  for(let j=0;j<24;j++){
   let x=Math.floor(rand()*.27*W);
   pine(x,161,Math.round(92-180*x/W+rand()*23),'#144b46');
  }
  for(let j=0;j<18;j++){
   let x=Math.floor(rand()*.27*W);
   pine(x,165,Math.round(77-185*x/W+rand()*29),'#0e3837');
  }
  ctx.restore();
 }
 ctx.save();ctx.translate(W/2,0);
 if(W<345){const scale=W/345;ctx.translate(0,180*(1-scale));ctx.scale(scale,scale);}
 const ink='#102b31',light='#587475',base='#22454a',black='#091f28';
 // Maple desktop with a beveled edge
 for(let i=0;i<23;i++)r(-157-i,147+i,314+i*2,1,i<2?'#603e39':i<4?'#f9c182':i<20?'#da8c55':'#ffbd76');
 for(let i=0;i<120;i++)r(-154+rand()*294,151+rand()*15,rand()*19+1,1,i%2?'#c67c4e':'#eea969');
 r(-180,170,360,10,'#784439');r(-179,170,358,3,'#ab5b39');r(-180,178,360,2,ink);
 r(-83,152,166,2,'#ad6146');
 function screen(x,y,w,h,n){
   let mid=x+Math.floor(w/2);
   r(mid-6,y+h-1,12,153-y-h,ink);r(mid-4,y+h,7,151-y-h,base);
   r(mid-19,151,39,3,ink);r(mid-16,150,33,2,light);
   r(x,y+1,w,h-2,ink);r(x+1,y,w-2,h,ink);r(x+2,y+1,w-4,1,light);
   r(x+3,y+3,w-6,h-8,black);
   ctx.save();ctx.translate(x+3,y+3);w-=6;h-=8;
   ctx.beginPath();ctx.rect(0,0,w,h);ctx.clip();
   const night=mode===2, pink=mode===1;
   r(0,0,w,h,grad(0,h,night?'#1e1d54':pink?'#76408c':'#57bdb2',night?'#9f7dd8':pink?'#ffb16b':'#ffe899'));
   const pos=n?13:w-24;
   if(night||pink||!n)disk(pos,Math.round(h*.42),Math.floor(h*.16),night?'#fff7ce':pink?'#ffda85':'#fff7c1');
   if(night)disk(pos-4,Math.round(h*.42)-3,Math.floor(h*.16),'#49417e');
   for(let i=0;i<45;i++)r(rand()*w,rand()*h*.63,night?1:rand()*9,1,night?'#fff9dc':'#ffffff48');
   for(let j=0;j<4;j++)for(let i=0;i<w;i++){
     let t=i+(n?82:0);
     let a=Math.floor(h*(.54+j*.113)+Math.sin(t*.094+j*4)*5+Math.sin(t*.19+j*2)*2+rand()*1.5);
     let color=(night?['#7361ad','#4d4189','#352b65','#171d40']:pink?['#c06c92','#984e85','#552f67','#251d43']:['#62b6a0','#348e82','#176667','#113c47'])[j];
     r(i,a,1,h,color);if(j>=2&&rand()<.24)pine(i,a+2,4+Math.floor(rand()*10),color);
   }
   if(mode===1){
    r(0,0,w,h,'#24103936');
    for(let dx of [-1,1]){r(w/2+dx*6-2,h/2,5,1,'white');r(w/2,h/2+dx*6-2,1,5,'white')}
   }
   if(night){r(0,0,w,5,black);r(0,h-5,w,5,black)}
   ctx.restore();
   r(x+w-4,y+h+5,2,1,'#6dffcc');
 }
 if(mode===0){screen(-87,79,86,59,0);screen(2,79,86,59,1)}
 else if(mode===1){screen(-63,70,126,70,0)}
 else screen(-78,64,156,80,0);
 // Speakers, desk mat and keyboard
 for(let x of [-98,98]){
  r(x-7,132,14,23,ink);r(x-6,133,12,20,base);
  disk(x,147,5,black);disk(x,147,3,light);disk(x,147,2,ink);disk(x,138,2,black);
 }
 r(-55,155,110,10,ink);r(-54,155,108,9,base);
 r(-38,156,57,8,black);r(-37,156,55,6,light);
 for(let i=0;i<3;i++)for(let j=0;j<14;j++)r(-37+j*4,156+i*2,3,1,mode===1?'#fca5cd':'#dbe7d9');
 r(-22,161,20,1,'#f3ebcf');disk(35,159,4,black);r(32,156,7,5,'#d4e3dc');r(35,156,1,3,light);
 // Terracotta pot and leaves
 r(-132,151,30,3,'#a85c40');r(-129,137,19,15,'#914535');r(-128,138,15,13,'#e07646');r(-126,138,4,12,'#ff995d');r(-131,135,23,5,'#ab5139');r(-131,135,23,3,'#ffa15d');
 for(let j=0;j<12;j++){
  let dx=rand()*38-19,dy=rand()*24+9;
  for(let i=0;i<=12;i++){
   let t=i/12,b=Math.floor(4*Math.sin(t*3.14));
   r(-120+dx*t-b,134-dy*t,2*b+1,3,['#084738','#10654b','#299358','#83c45d'][j%4]);
  }
 }
 // Ceramic mug
 r(114,153,23,2,'#a35c44');r(128,141,9,9,ink);r(129,142,7,7,'#ffda9c');r(129,144,5,4,'#da8c55');
 r(113,138,18,15,ink);r(114,139,16,13,'#ffe5aa');r(114,139,4,12,'#fff9d4');r(115,139,14,2,'#714438');
 for(let j=0;j<13;j++)r(120+Math.sin(j*.55)*2,134-j,2,1,'#ffffffb3');
 ctx.restore();
}
const hints=['Both monitors on, desk speakers selected, work apps open.','One high-refresh display, headphones connected, Steam open.','TV set as primary, audio routed to the TV, desktop monitors off.'];
buttons.forEach((b,i)=>b.addEventListener('click',()=>{
 mode=i;buttons.forEach((a,j)=>a.setAttribute('aria-pressed',i===j));document.getElementById('caption').textContent=hints[i];draw();
}));
new ResizeObserver(draw).observe(canvas);draw();

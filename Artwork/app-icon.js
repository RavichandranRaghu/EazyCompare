// Eazy Compare program icon: the two leaves of logo.js as a pencil sketch, with fewer lines in small sizes.
// render.js makes Src/res/Merge.ico and Src/res/LogoImages from it.
// "node Artwork/app-icon.js <folder>" writes one SVG for each size.
// Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
// SPDX-License-Identifier: GPL-2.0-or-later
const fs = require('fs'), path = require('path');
const LEFT='M32 61C7 55-1 30 5 4C29 9 43 33 32 61Z',RIGHT='M32 61C57 55 65 30 59 4C35 9 21 33 32 61Z';
const TEAL='#17909A',TEAL2='#0A5560',ORANGE='#F28C22',ORANGE2='#BC560C',PENCIL='#22343A';
// "id" keeps the names unique when several icons are on one page
function sketch(size,id=''){
 let seed=5;const R=()=>(seed=(seed*16807)%2147483647)/2147483647,J=a=>(R()-.5)*2*a,f=n=>+n.toFixed(2);
 const lv=size>=96?3:size>=48?2:size>=28?1:0;
 const gap=[0,4.6,2.7,1.25][lv],w=[0,1.7,1.15,.62][lv];
 // strokes of a pencil across a leaf
 const hatch=(ang,g,c,o,wd,from=-14,to=80)=>{let s=`<g transform="rotate(${ang} 32 32)" stroke="${c}" stroke-width="${wd}" fill="none" stroke-linecap="round">`;for(let y=from;y<to;y+=g){let x=-16;while(x<80){const l=22+R()*26,a=y+J(g*.3),b=y+J(g*.4);s+=`<path d="M${f(x)} ${f(a)}Q${f(x+l/2)} ${f((a+b)/2+J(.5))} ${f(x+l)} ${f(b)}" opacity="${f(o*(.7+R()*.45))}"/>`;x+=l*.93}}return s+'</g>'};
 const leaf=(name,p,c,c2,light,ang)=>{let s=`<path d="${p}" fill="${light}"/>`;if(lv===0)return `<path d="${p}" fill="${c}"/>`;
  s+=`<g clip-path="url(#${name}${id})"><path d="${p}" fill="${c}" opacity="${[0,.55,.42,.34][lv]}"/>`+hatch(ang,gap,c,.95,w);
  if(lv>1)s+=hatch(ang+17,gap*1.25,c,.7,w)+`<g mask="url(#low${id})">`+hatch(ang+66,gap*1.1,c2,.6,w)+(lv>2?hatch(ang-14,gap,c2,.5,w):'')+'</g>';return s+'</g>'};
 // the stalk line and the veins, mirrored for the right leaf
 const veins=()=>{if(lv<1)return'';let s='<path d="M31 57C27 40 19 21 8 8"/>';if(lv>1)s+=`<g stroke-width="${lv>2?.55:.85}" opacity=".85"><path d="M29 47C23 45 16 41 11.500 35"/><path d="M26 37C20 35 13 30 8.500 24"/><path d="M21.500 27C17 25 11 21 7 15.500"/><path d="M21.700 27C23.500 24 23.500 19.500 22.500 16"/></g>`;return `<g stroke="${PENCIL}" fill="none" stroke-linecap="round" stroke-width="${[0,1.8,1.2,.85][lv]}" opacity=".85">${s}</g>`};
 const line=[2.6,2.3,1.75,1.15][lv];
 // the outline is drawn twice, like a hand does it
 const side=(q,wd,o)=>`<path d="M${q.map(p=>p.map(v=>f(v+(lv>1?J(lv>2?.45:.25):0))).join(' ')).join(' ').replace(/^(\S+ \S+) /,'$1C')}" stroke-width="${f(wd)}" opacity="${o}"/>`;
 const LS=[[[33.2,61.6],[7,55],[-1,30],[4.7,2.8]],[[3.6,3.7],[29,9],[43,33],[31.6,62]]];
 const edge=m=>{let s='';for(const q of LS){const k=lv>1?q:q.map((p,i)=>i===0||i===3?[Math.min(Math.max(p[0],5),32),Math.min(Math.max(p[1],4),61)]:p);s+=side(k,line,1);if(lv>1)s+=side(k,line*.6,.75);if(lv>2)s+=side(k,line*.45,.6)}return `<g fill="none" stroke="${PENCIL}" stroke-linecap="round" stroke-linejoin="round"${m?' transform="matrix(-1 0 0 1 64 0)"':''}>${s}</g>`}; const over=`<g clip-path="url(#left${id})"><path d="${RIGHT}" fill="${lv?'#2d7f86':TEAL2}"/>${lv?`<g clip-path="url(#right${id})">${hatch(-52,gap*.8,TEAL2,.95,w*1.1)}${lv>1?hatch(34,gap,'#06343c',.7,w):''}</g>`:''}</g>`;
 const grain=lv>1?`<filter id="grain${id}" x="-5%" y="-5%" width="110%" height="110%"><feTurbulence type="fractalNoise" baseFrequency="${lv>2?1.6:1.1}" numOctaves="2" seed="3" result="n"/><feColorMatrix in="n" type="matrix" values="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 -2 2.25" result="g"/><feComposite in="SourceGraphic" in2="g" operator="in"/></filter>`:'';
 // smaller than the picture, so that the thick outline fits
 return `<svg xmlns="http://www.w3.org/2000/svg" width="${size}" height="${size}" viewBox="0 0 64 64"><defs><clipPath id="left${id}"><path d="${LEFT}"/></clipPath><clipPath id="right${id}"><path d="${RIGHT}"/></clipPath>${lv>1?`<linearGradient id="fade${id}" x1="0" y1="0" x2="0" y2="1"><stop offset=".3" stop-color="#000"/><stop offset=".85" stop-color="#fff"/></linearGradient><mask id="low${id}" maskUnits="userSpaceOnUse" x="-8" y="-8" width="80" height="80"><rect x="-8" y="-8" width="80" height="80" fill="url(#fade${id})"/></mask>`:""}${grain}</defs><g transform="translate(32 32.5) scale(.955) translate(-32 -32.5)"><path d="${LEFT}${RIGHT}" fill="#fff"/><g${lv>1?` filter="url(#grain${id})"`:''}>${leaf('left',LEFT,TEAL,TEAL2,'#d5eeec',-42)}${leaf('right',RIGHT,ORANGE,ORANGE2,'#ffe7c4',42)}${over}${veins()}<g transform="matrix(-1 0 0 1 64 0)">${veins()}</g></g><g${lv>2?` filter="url(#grain${id})"`:""}>${edge(0)}${edge(1)}</g></g></svg>\n`}
module.exports = sketch;
if (require.main === module && process.argv[2])
	for (const size of [16, 20, 24, 32, 40, 48, 64, 70, 80, 96, 128, 150, 256])
		fs.writeFileSync(path.join(process.argv[2], `app-icon-${size}.svg`), sketch(size, size));

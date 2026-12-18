// Verifica a seção que o linker conservou, não apenas o cabeçalho gerado.
import {readFileSync,writeFileSync} from 'node:fs';
import {join} from 'node:path';
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';
const dir=process.argv[2], elf=join(dir,'sdk/cpu/br28/tools/sdk.elf');
const asset=JSON.parse(readFileSync(join(dir,'asset.json')));
const data=readFileSync(elf);
const symbols=readFileSync(join(dir,'symbols.txt'),'utf8').split('\n');
const rows=symbols.filter(s=>s.endsWith(' cezbyte_pixels'));
assert.equal(rows.length,1);
const [,addr,size,,,,index]=rows[0].trim().split(/\s+/);
assert.equal(Number(size),asset.bytes);
assert.equal(asset.bytes,asset.width*asset.height*2);
const sections=execFileSync('readelf',['-SW',elf],{encoding:'utf8'}).split('\n');
const section=sections.find(s=>s.trim().startsWith('['+index.padStart(2)+']'));
const [,base,offset,extent]=section.match(/\.text\s+PROGBITS\s+(\w+)\s+(\w+)\s+(\w+)/);
const relative=parseInt(addr,16)-parseInt(base,16);
assert(relative>=0 && relative+asset.bytes<=parseInt(extent,16));
const start=parseInt(offset,16)+relative;
const actual=data.subarray(start,start+asset.bytes);
const header=readFileSync(join(dir,'cezbyte_pixels.h'),'utf8');
const expected=Buffer.from(header.split('{')[1].match(/\d+/g).map(Number));
assert(actual.equals(expected),'Pixels divergentes no ELF');
console.log('Pixels RGB565 idênticos ao cabeçalho:',actual.length);
if(process.argv[3]){
    // Página local de inspeção baseada nos bytes extraídos do ELF. Nenhuma conexão.
    const html=`<!doctype html><meta charset="utf-8"><title>CEZBYTE · inicialização simulada</title>
    <style>body{display:grid;margin:0;min-height:100vh;place-items:center;background:#222}canvas{background:white}</style>
    <canvas width="368" height="448"></canvas>
    <script>
    const ctx=document.querySelector('canvas').getContext('2d'),w=${asset.width},h=${asset.height};
    const rgb=atob('${actual.toString('base64')}'), image=ctx.createImageData(w,h);
    for(let i=0;i<w*h;i++){
        const v=rgb.charCodeAt(i*2)*256+rgb.charCodeAt(i*2+1);
        image.data.set([(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31,255],4*i);
    }
    ctx.putImageData(image,(368-w)>>1,(448-h)>>1);
    </script>`;
    writeFileSync(process.argv[3],html);
}

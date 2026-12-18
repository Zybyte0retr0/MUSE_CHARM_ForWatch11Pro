// Conversão de formato para LVGL v8, RGB565 com LV_COLOR_16_SWAP=1.
// A entrada nunca é regravada. Transparência é composta sobre o painel branco.
import {readFileSync, writeFileSync} from 'node:fs';
import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';

const [source, destination] = process.argv.slice(2);
const png = readFileSync(source);
if (png.length < 33 || png.subarray(0, 8).toString('hex') !== '89504e470d0a1a0a'
    || png.toString('ascii',12,16) !== 'IHDR') throw Error('É necessário um PNG.');
const w = png.readUInt32BE(16), h = png.readUInt32BE(20);
if (!w || !h || w*h > 16000000) throw Error('Dimensões inválidas.');
const scale = Math.min(336/w, 300/h, 1);
const width = Math.max(1, Math.round(w*scale));
const height = Math.max(1, Math.round(h*scale));
const rgb = execFileSync('magick', ['png:-[0]', '-background', 'white', '-alpha', 'remove',
    '-alpha', 'off','-resize', width+'x'+height+'!', '-depth', '8', 'rgb:-'],
    {input:png, timeout:20000, maxBuffer:1024*1024});
if (rgb.length !== width*height*3) throw Error('Tamanho de canal inesperado.');
let result = '#define CEZBYTE_W '+width+'\n#define CEZBYTE_H '+height+
    '\nstatic const uint8_t cezbyte_pixels[] = {\n';
for (let i=0; i<rgb.length; i+=3) {
    const v=((rgb[i]>>3)<<11)|((rgb[i+1]>>2)<<5)|(rgb[i+2]>>3);
    result += (v>>8)+','+(v&255)+','+(i%48===45?'\n':'');
}
writeFileSync(destination, result+'\n};\n', {flag:'wx'});
console.log(JSON.stringify({sha256:createHash('sha256').update(png).digest('hex'),
    width, height, bytes:width*height*2}));

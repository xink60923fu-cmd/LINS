const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert'),crypto=require('node:crypto')
const {createCanvas}=require('@napi-rs/canvas')
const html=fs.readFileSync('studio.html','utf8').replace(/\r\n/g,'\n')
const script=html.split('<script>')[1].split('</script>')[0]
assert(html.includes("script-src 'sha256-"+crypto.createHash('sha256').update(script).digest('base64')+"'"))
const tpl=html.split('<template id="numberTemplate">')[1].split('</template>')[0]
const ids=Array.from(tpl.matchAll(/\bid="([^"]+)"/g),x=>x[1])
assert.equal(ids.length,new Set(ids).size)
const node=()=>({value:'',checked:false,selectedIndex:0,style:{},children:[],classList:{add(){},toggle(){}},setAttribute(){},addEventListener(){},append(...a){this.children.push(...a)},replaceChildren(...a){this.children=a},previousElementSibling:{style:{}}})
const nodes=Object.fromEntries(ids.map(k=>[k,node()]))
const root={querySelectorAll:()=>[],getElementById(k){assert(nodes[k],k);return nodes[k]}}
const d={createElement(tag){return tag==='canvas'?createCanvas(1,1):node()}}
for(let tag of ['before','after'])Object.assign(nodes[tag]=createCanvas(1,1),node())
const src=createCanvas(400,300)
const injected=script.slice(script.indexOf('function safePart'),script.indexOf('function download'))+
 script.slice(script.indexOf('function setupBatch'),script.indexOf('if($("numberPage").attachShadow')).trim().slice(0,-1)+
 ';return {numberItem,extract,settings,drawMark,formatFor,setItems,run,getItems:()=>items}}'
const ctx={window:{addEventListener(){}},document:d,atob,File,Uint8Array,Blob,TextEncoder,createImageBitmap:async()=>src,setTimeout,console}
vm.runInNewContext(injected,ctx)
const a=ctx.setupBatch(root)
assert.equal(a.extract('演员_0052_正面.jpg'),'0052')
assert.equal(a.extract('演员_A20_1.png'),null)
assert.equal(ctx.photoName('../sample.bat','image/png'),'sample.png')
assert.throws(()=>ctx.restorePhoto('data:image/jpeg;base64,AAAA','foo.jpg'))
assert.throws(()=>ctx.safePart('..'));assert.throws(()=>ctx.safePart('x/y'))
assert.equal(ctx.restorePhoto('data:image/png;base64,'+src.toBuffer('image/png').toString('base64'),'1.exe').name,'1.png')
nodes.rule.value='seq';nodes.seed.value='009';assert.equal(a.numberItem({},2),'011')
nodes.rule.value='manual';nodes.seed.value='中文';assert.equal(a.numberItem({},0),'中文')
assert.equal(a.numberItem({override:'007'},0),'007')
nodes.rule.value='actor';nodes.format.value='png';nodes.unit.value='percent';nodes.background.checked=true;nodes.bgColor.value='#ffffff';nodes.color.value='#000000';nodes.font.value='Arial';nodes.weight.value='700'
for(let corner=0;corner<4;corner++){
 nodes.corner.selectedIndex=corner
 const c=createCanvas(400,300).getContext('2d')
 a.drawMark(c,400,300,'0052',a.settings())
 assert(c.getImageData(corner%2?392:8,corner>1?292:8,1,1).data[3]>0)
}
a.setItems([{file:{},name:'演员_0052_正面.jpg',path:'x',dirs:[],selected:true},{file:{},name:'无编号.png',path:'y',dirs:[],selected:true}],'test',null)
assert.equal(nodes.run.disabled,false)
assert.equal(nodes.list.children.length,2)
assert.equal(a.getItems()[0].id,'0052')
assert.equal(a.getItems()[1].id,null)
console.log('Number page, template, CSP, file validation, four corners and batch list passed')
const work=fs.readFileSync('工作量计算器.html')
assert.equal(crypto.createHash('sha256').update(work).digest('hex'),'207e1bcae25efc98775ef115f72f71b0d980ac6803d8a612e2e29ecb1ed8d430')
const js=work.toString().split('<script>')[1].split('</script>')[0]
new Function(js)
const monthCheck=js.slice(0,js.indexOf('function metrics'))+
 js.slice(js.indexOf('function metrics'),js.indexOf('function renderRows'))+
 'data().qty["0"]=12;metrics()[0].h'
assert.equal(vm.runInNewContext(monthCheck,{localStorage:{getItem(){}},structuredClone}),5)
console.log('Calculator SHA-256, JS syntax and default 12 × 25 min = 5h passed')

const palette=fs.readFileSync('配色方案生成器最终版.html')
assert.equal(crypto.createHash('sha256').update(palette).digest('hex'),'06d64eb62f71623932dcda194402e6ba1b8dc334a4babf63ed76ce993cb02cb3')
const snippets=palette.toString().split('<script>').slice(1)
assert.equal(snippets.length,2)
for(let source of snippets)new Function(source.split('</script>')[0])
console.log('Palette original SHA-256 and both scripts passed')

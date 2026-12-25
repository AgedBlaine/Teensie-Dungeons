// Stable numeric prefixes are the IDs used in saves and release patches.
const fs=require('fs'),path=require('path')
process.chdir(__dirname)
const read=file=>JSON.parse(fs.readFileSync(file,'utf8').replace(/^\uFEFF/,''))
const catalog=read('Content/catalog.json')
for(const section of ['Classes','Skills','Gear','Monsters','Summons','Dungeon']){
    const folder=path.join('Content',section)
    const files=fs.readdirSync(folder).filter(f=>f.endsWith('.json')).sort((a,b)=>parseInt(a)-parseInt(b))
    catalog[section]=files.map((file,i)=>{
        if(!/^\d+-/.test(file)||parseInt(file)!==i)throw Error('Missing or duplicate '+section+' ID '+i+' at '+file)
        return read(path.join(folder,file))
    })
}
for(const section of ['Passives','Effects','EffectRules','TechniqueRules','Presentation','Statuses','Glossary'])catalog[section]=read('Content/'+section+'.json')
if(!catalog.Classes.length || !catalog.Dungeon.length || !catalog.Monsters.length)throw Error('Empty catalog section')
const out='data/catalog.json'
const bytes=JSON.stringify(catalog,null,2)+'\n'
if(!fs.existsSync(out)||fs.readFileSync(out,'utf8').replace(/\r\n/g,'\n')!==bytes){
    fs.writeFileSync(out+'.tmp',bytes)
    fs.renameSync(out+'.tmp',out)
    console.log('Updated runtime catalog')
}

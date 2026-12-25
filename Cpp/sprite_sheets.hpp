#pragma once
// One independent mip chain per cell. Never sample across atlas boundaries,
// even when a large portrait is reduced to a tiny turn-order thumbnail.
namespace sheets {
struct Layout { int cols, rows; bool grayscale=false; };
const map<string,Layout> builtins={
    {"abilities",{8,6}},{"accessories",{7,3}},{"actors",{4,2,true}},
    {"beasts1",{5,2,true}},{"beasts2",{5,2,true}},{"beasts3",{5,2,true}},
    {"enemytech",{4,4}},{"classgear",{7,3}},{"cryptfolk",{3,3,true}},{"gear",{4,4}},{"icons",{4,3}},
    {"party0",{5,2,true}},{"party1",{5,2,true}},{"party2",{5,1,true}},
    {"party3",{5,1,true}},{"recruitgear",{5,1}},{"recruiticons",{3,2}},
    {"partyAttacking0",{5,2,true}},{"partyAttacking1",{5,2,true}},{"partyAttacking2",{5,2,true}},
    {"partyDamaged0",{5,2,true}},{"partyDamaged1",{5,2,true}},{"partyDamaged2",{5,2,true}},
    {"status",{4,2,true}},{"tideicons",{5,2}},{"consumables",{5,2}}
};
auto layouts=builtins;
map<int,pair<string,int>> enemies;
void loadEnemySheets(){
    auto manifest=J::parse(ifstream("data/enemy-sheets.json"));
    for(auto &sheet:manifest){
        string name=sheet.at("Name");
        int cols=sheet.at("Columns"), rows=sheet.at("Rows"), first=sheet.at("First");
        if(cols<1 || rows<1 || cols>64 || rows>64 || first<36 || first>100000 || layouts.count(name) ||
           fs::path(name).filename()!=name || !fs::is_regular_file("data/Art/"+name+".png"))
            throw runtime_error("Invalid enemy sheet: "+name);
        layouts[name]={cols,rows,true};
        for(int i=0;i<cols*rows;++i)if(!enemies.emplace(first+i,make_pair(name,i)).second)
            throw runtime_error("Overlapping enemy atlas IDs: "+name);
    }
}
#include "load_registry.hpp"
int cut(const string &name,int row,int col,int width,int cols){
    static constexpr int heroes[][6]={{0,411,796,1197,1577,1975},
        {0,394,785,1181,1594,1974},{0,397,803,1166,1599,1974}};
    if(name=="party0")return heroes[0][col];
    if(name=="party1")return heroes[1+row][col];
    if(name=="beasts2" && row==1 && col==4)return int(roundf(.784f*width));
    if(name=="icons" && row==0 && col==1)return 377; // sword flame
    if(name=="actors" && row==1){
        if(col==2)return 875; // shaman staff
        if(col==3)return 1305; // king's mace
    }
    return (col*width+cols/2)/cols;
}
void upload(const string &key,Image src,bool gray){
    for(int pass=0;pass<=(gray?1:0);++pass){
        if(pass){
            auto pixels=static_cast<Color*>(src.data);
            for(int i=0;i<src.width*src.height;++i){
                auto &c=pixels[i];
                c.r=c.g=c.b=(54*c.r+183*c.g+19*c.b)/256;
            }
        }
        auto t=LoadTextureFromImage(src);
        if(!t.id)throw runtime_error("Texture upload failed: "+key);
        GenTextureMipmaps(&t);
        SetTextureWrap(t,TEXTURE_WRAP_CLAMP);
        textures[pass?key+"-inactive":key]=t;
    }
}
map<fs::path,fs::file_time_type> stamps;
void load(const fs::path &path){
    stamps[path]=fs::last_write_time(path);
    string name=path.stem().string();
    Image src=LoadImage(path.string().c_str());
    if(!src.data)throw runtime_error("Missing image: "+name);
    ImageFormat(&src,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    if(!layouts.count(name)){
        upload(name,src,name=="fire");
        UnloadImage(src);
        return;
    }
    auto [cols,rows,gray]=layouts.at(name);
    for(int j=0;j<rows;++j){
        int y0=(j*src.height+rows/2)/rows,y1=((j+1)*src.height+rows/2)/rows;
        if(name=="status"){
            if(j==0)y1=int(roundf(.47f*src.height));
            else y0=int(roundf(.477f*src.height));
        }
        for(int i=0;i<cols;++i){
            int x0=cut(name,j,i,src.width,cols),x1=cut(name,j,i+1,src.width,cols);
            string key=name+"/"+str(j*cols+i);
            if(x0<0 || x1>src.width || x0>=x1)throw runtime_error("Bad sprite bounds: "+key);
            Image cell=ImageFromImage(src,{float(x0),float(y0),float(x1-x0),float(y1-y0)});
            if(testing){
                auto p=static_cast<Color*>(cell.data);
                auto edge=[&](int x,int y){
                    if(p[y*cell.width+x].a>32)throw runtime_error("Sprite touches boundary: "+key);
                };
                for(int x=0;x<cell.width;++x){edge(x,0);edge(x,cell.height-1);}
                for(int y=0;y<cell.height;++y){edge(0,y);edge(cell.width-1,y);}
            }
            // Preserve proportions for the nonuniform cuts in the older sheets.
            if(name=="actors" || name=="icons"){
                int side=max(cell.width,cell.height);
                ImageResizeCanvas(&cell,side,side,(side-cell.width)/2,(side-cell.height)/2,BLANK);
            }
            upload(key,cell,gray);
            UnloadImage(cell);
        }
    }
    UnloadImage(src);
}
}

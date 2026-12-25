#pragma once
namespace combatFx {
struct Cue { Game::Feedback result; float start; };
vector<Cue> events;
void collect(){
    erase_if(events,[](const Cue &c){return now-c.start>1.05f;});
    for(auto &f:game.feedback){
        float start=now+animation().value("ImpactDelay",.075f);
        for(auto &c:events)if(c.result.id==f.id){
            start=max(start,c.start+.19f);
        }
        events.push_back({f,start});
    }
    game.feedback.clear();
}
float beat(const Cue &c){
    float age=now-c.start;
    float gap=animation().value("HitSpacing",.095f);
    return age<0?age:age-gap*min(int(age/gap),clamp(c.result.blows-1,0,4));
}
// Keep the pose through recoil zero crossings and between consecutive blows.
const Cue *impactCue(int id){
    for(auto it=events.rbegin();it!=events.rend();++it){
        auto &f=it->result;
        float t=beat(*it);
        if(f.id==id && (f.hp<0 || f.blows) && t>=0 && t<animation().value("DamageSeconds",.36f))
            return &*it;
    }
    return nullptr;
}
float recoil(const Cue *cue){
    if(!cue)return 0;
    float t=beat(*cue);
    return (cue->result.hp<0?1.f:.45f)*sinf(26*t)*expf(-animation().value("Decay",6.f)*t)*1.55f;
}
bool acting(int id){
    float age=now-hitAt;
    return game.source==id && age>=0 && age<animation().value("AttackSeconds",.42f);
}
HeroPose pose(int id,const Cue *cue){
    if(cue || (game.burnActor==id && now>=burnAt && now-burnAt<animation().value("DamageSeconds",.36f)))
        return HeroPose::Damaged;
    return acting(id)?HeroPose::Attacking:HeroPose::Neutral;
}
void burst(float x,float y,float age,Ink color,bool blocked){
    float t=age/.32f;
    if(t<0 || t>=1)return;
    float fade=1-t;
    dl->AddCircle({x,y},18+80*(1-fade*fade),rgb(color,int(220*fade)),48,5*fade);
    for(int i=0;i<12;++i){
        float a=i*PI/6+.28f, dx=cosf(a),dy=sinf(a);
        float r=24+(54+i%3*15)*sqrtf(t),len=(i%2?29:52)*fade;
        P p{x+dx*r,y+dy*r};
        float w=6*fade;
        dl->AddTriangleFilled(p,{p.x-dx*len-dy*w,p.y-dy*len+dx*w},
                               {p.x-dx*len+dy*w,p.y-dy*len-dx*w},rgb(color,int(255*fade)));
    }
    if(!blocked){
        float s=fade*fade;
        for(int j=0;j<3;++j){
            float w=(19-7*j)*s;
            dl->AddTriangleFilled({x-80*s,y+54*s},{x-w,y-w},{x+86*s,y-66*s},
                                   rgb(j==0?0x7a172c:j==1?0xff8024:0xfff9c9,int(255*fade)));
        }
    }
    affliction::star(x,y,32*fade*fade,.16f,true);
}
void draw(){
    constexpr unsigned hues[]={0xffdf61,0x77eeff,0xd785ff,0xff525c,0xa29bdb,0xffda50,0xc5c6cc,0xff8928};
    for(auto &c:events){
        auto &f=c.result;
        float t=now-c.start;
        if(t<0 || t>=1.05f)continue;
        float x=combatX(f.id>=4,f.rank);
        bool blocked=f.blows && !f.hp;
        bool heal=f.hp>0;
        if(f.blows || f.hp<0)burst(x,281,beat(c),blocked?0x88dcff:0xffaf36,blocked);
        int status=-1;
        bool cleanse=false;
        for(int j=0;j<8;++j){
            if(f.status[j]>0 && status<0)status=j;
            if(f.status[j]<0)cleanse=true;
        }
        bool boon=heal || cleanse || f.ward>0 || f.armor>0 || f.cover>0 || f.special;
        if(boon || status>=0){
            unsigned hue=heal?0x52ff9c:status>=0?hues[status]:cleanse?0x8affdf:f.ward?0xe297ff:0x85dfff;
            float glow=sinf(PI*t/1.05f);
            for(int j=0;j<5;++j)circle(x,285,48+j*13,rgb(hue,int(18*glow)));
            dl->AddEllipse({x,353-104*t},{73+14*glow,14},rgb(hue,int(230*glow)),0,48,4);
            for(int i=0;i<10;++i){
                float p=(t-.035f*i)/.71f;
                if(p<0 || p>1)continue;
                float a=i*2.4f+1.9f*p;
                float px=x+cosf(a)*(59+i%3*9),py=350-166*p+14*sinf(a);
                float s=(6+i%4)*sinf(PI*p);
                circle(px,py,s*1.9f,rgb(hue,76));
                if(heal && i%2){
                    for(int j=0;j<2;++j){
                        Ink fill=j?rgb(0xd7ffdb):rgb(0x108658);
                        float w=s*(j?.55f:1.f);
                        box(center(px,py,2*s,w),fill,0,2);
                        box(center(px,py,w,2*s),fill,0,2);
                    }
                }else if(boon)affliction::star(px,py,s,a,true);
                else{
                    circle(px,py,s,ink);circle(px,py,.79f*s,rgb(hue));
                    circle(px-s*.25f,py-s*.29f,.24f*s,cream);
                }
            }
        }
        // Fade the complete outlined callouts together, including status artwork.
        int first=dl->VtxBuffer.Size;
        float y=218-51*t, pop=1+.38f*sinf(min(t*14,PI));
        // Stagger consecutive results on the same unit without stacking labels.
        for(auto &next:events)if(next.result.id==f.id && next.start>c.start && now>=next.start){
            y-=min(90.f,(now-next.start)*480);
            break;
        }
        if(f.hp){
            text((heal?"+":"")+str(f.hp),x,y,43*pop,heal?mint:rgb(0xff7758),128,true);
            y+=42;
        }else if(blocked){
            text("Blocked",x,y,25*pop,rgb(0xb4eaff),138,true);y+=33;
        }
        for(int j=0;j<8;++j)if(f.status[j]>0){
            box(center(x,y,146,34),rgb(0x201629,240),rgb(hues[j]),12,2);
            statusDie(j,f.status[j],x-52,y,36,now);
            text(conditions[j]+" +"+str(f.status[j]),x+17,y,19,rgb(hues[j]),105);
            y+=38;
        }
        auto label=[&](string name,int n,Ink color){
            if(!n)return;
            text(name+" "+(n>0?"+":"")+str(n),x,y,23*pop,color,146,true);y+=30;
        };
        label("Ward",f.ward,rgb(0xeabfff));
        label("Armor",f.armor,rgb(0xace6ff));
        if(cleanse)text("Purged",x,y,24,mint,130,true);
        float fade=clamp((1.05f-t)*5,0.f,1.f);
        for(int i=first;i<dl->VtxBuffer.Size;++i){
            auto &col=dl->VtxBuffer[i].col;
            col=(col&0xffffff)|(unsigned((col>>24)*fade)<<24);
        }
    }
}
}

#pragma once
namespace pointers {
// Disposable previews only. Never send game actions over this channel.
#pragma pack(push,1)
struct Placement { uint16_t key; uint8_t die,slot; };
struct Sample {
    uint64 room;
    uint32_t revision;
    uint16_t seq;
    int16_t x,y;
    uint8_t screen,style,held,gear,unit;
    Placement placed[32];
};
#pragma pack(pop)
constexpr int header=offsetof(Sample,placed);
struct Peer {
    uint64 user=0;
    Sample data{};
    int count=0;
    float seen=-10;
    P pos{};
};
array<Peer,4> peers;
Sample last{};
int previousSize=0;
float sent=-10;
uint16_t serial=0;
uint64 room=0;
int screen(){
    if(guide)return 250;
    if(bagOpen)return 251;
    return view==Play?32+int(game.phase):int(view);
}
bool online(){return !testing && lobby->steam && lobby->id && lobby->seat()>=0;}
P position(const Sample &s){
    float x=s.x;
    if(s.unit && view==Play){
        int id=s.unit-1;
        int rank=indexOf(id>=4?game.foes:game.party,id);
        if(rank>=0)x+=combatX(id>=4,rank);
    }
    return {clamp(x,-margin,1440+margin),clamp(float(s.y),-padY,900+padY)};
}
bool accept(Peer &peer,uint64 sender,const void *bytes,int size){
    if(size<header || size>int(sizeof(Sample)) || (size-header)%sizeof(Placement))return false;
    Sample next{};memcpy(&next,bytes,size);
    if(next.room!=room || next.style>2)return false;
    bool fresh=peer.user!=sender || now-peer.seen>2 || next.screen!=peer.data.screen;
    if(peer.user==sender && now-peer.seen<2 && int16_t(next.seq-peer.data.seq)<=0)return false;
    peer.user=sender;peer.seen=now;peer.count=(size-header)/sizeof(Placement);
    peer.data=next;
    if(fresh)peer.pos=position(next);
    return true;
}
void poll(){
    if(room!=lobby->id){
        room=lobby->id;peers={};previousSize=0;sent=-10;
    }
    if(!online())return;
    SteamNetworkingMessage_t *batch[32];
    int n=SteamNetworkingMessages()->ReceiveMessagesOnChannel(pointerChannel,batch,32);
    for(int j=0;j<n;j++){
        auto m=batch[j];
        auto user=m->m_identityPeer.GetSteamID64();
        int seat=indexOf(lobby->members,user);
        if(user && seat>=0 && user!=lobby->self)accept(peers[seat],user,m->m_pData,m->m_cbSize);
        m->Release();
    }
    for(auto &p:peers){
        P dest=position(p.data);
        float w=1-expf(-dt*42);
        p.pos.x+=(dest.x-p.pos.x)*w;p.pos.y+=(dest.y-p.pos.y)*w;
    }
}
bool visible(int i){
    auto &p=peers[i];
    return p.user && p.user==lobby->members[i] && p.data.screen==screen() && now-p.seen<2;
}
void publish(bool inside){
    if(!online() || now-sent<.049f || count_if(lobby->members.begin(),lobby->members.end(),[](auto m){return m!=0;})<2)return;
    Sample s{};
    s.room=room;s.revision=lobby->revision;s.screen=inside?screen():255;
    s.x=int16_t(roundf(mouse.x));s.y=int16_t(roundf(mouse.y));
    // The stage widens on wide displays. Keep a pointer over the same fighter.
    if(inside && !guide && !bagOpen && view==Play && (game.phase==Battle || game.phase==Enemy)){
        for(int i=0;i<8;i++){
            int rank=indexOf(i>=4?game.foes:game.party,i);
            if(rank<0)continue;
            float centerX=combatX(i>=4,rank);
            if(over(center(centerX,279,158,251))){
                s.unit=i+1;s.x=int16_t(roundf(mouse.x-centerX));break;
            }
        }
    }
    s.style=inspectHint?1:0;
    int count=0;
    if(view==Play && game.phase==Battle && localTurn() && !guide && !bagOpen && !boardFlip){
        s.held=drag+1;s.gear=page;
        if(game.target>=0)s.style=2;
        for(auto &[key,row]:game.slots)for(int j=0;j<int(row.size());j++)
            if(row[j]>=0 && count<32)s.placed[count++]={uint16_t(key),uint8_t(row[j]),uint8_t(j)};
    }
    int size=header+count*sizeof(Placement);
    if(size==previousSize && !memcmp(&s,&last,size) && now-sent<.7f)return;
    last=s;previousSize=size;sent=now;
    s.seq=++serial;
    for(auto id:lobby->members)if(id && id!=lobby->self){
        SteamNetworkingIdentity to{};to.SetSteamID64(id);
        SteamNetworkingMessages()->SendMessageToUser(to,&s,size,
            k_nSteamNetworkingSend_UnreliableNoNagle|k_nSteamNetworkingSend_AutoRestartBrokenSession,pointerChannel);
    }
}
void combat(){
    // Stage temporary visual assignments for spectators, restoring input state before processing commands.
    int seat=game.actor<4?lobby->controller(game.actor):0;
    bool watch=online() && game.phase==Battle && !game.awaitingRoll && !localTurn() &&
        visible(seat) && !guide && !bagOpen && !inspectOpen && !boardFlip &&
        peers[seat].data.revision==lobby->revision;
    if(!watch){stage();desk();return;}
    auto &p=peers[seat];
    auto old=move(game.slots);game.slots.clear();
    int target=exchange(game.target,-1),first=exchange(game.first,-1),oldPage=page;
    page=p.data.gear;
    peerPoint=p.pos;
    for(int j=0;j<p.count;j++){
        auto a=p.data.placed[j];
        if(a.key>=formBase && a.key<itemBase && game.hero().form<0)continue;
        game.command({Slot,a.die,a.key,a.slot});
    }
    if(p.data.held && game.loose(p.data.held-1))peerDrag=p.data.held-1;
    int aim=exchange(game.target,-1);
    stage();
    game.target=aim;
    if(aim>=0 && p.data.style==2 && p.data.unit && game.validTarget(p.data.unit-1)){
        int id=p.data.unit-1;
        float x=combatX(id>=4,indexOf(id>=4?game.foes:game.party,id));
        box(center(x,269,id>=4 && game.spawnedCount<4?194:161,224),0,
            id>=4?rgb(0xff534e):rgb(0x58ee90),20,4);
    }
    if(inspectOpen || hoveredUnit>=0)game.target=-1;
    desk();
    if(game.target>=0 && !boardFlip && aimSource.x>0 && p.data.style==2)
        targetingArrow(aimSource,peerPoint,friendly(game.activeTech(aim)));
    peerDrag=-1;page=oldPage;game.target=target;game.first=first;game.slots=move(old);
}
void draw(P pos,bool question,int player){
    float x=pos.x,y=pos.y;
    constexpr Ink colors[]={rgb(0xffd66f),rgb(0x89ddff),rgb(0x97f1bc),rgb(0xffabcb)};
    Ink accent=player?colors[player-1]:rgb(0xff6556);
    if(question){
        circle(x+10,y+12,16,ink);circle(x+10,y+12,13,gold);
        circle(x+10,y+12,10,brown);text("?",x+10,y+11,21,cream);
    }else{
        // Round the shaft and the three corners without shifting the tip hotspot.
        for(int i=0;i<3;++i){
            float radius=6-i*1.65f;
            Ink fill=i==0?ink:i==1?rgb(0xba5d23):gold;
            line(x+12,y+17,x+21,y+32,fill,2*radius);
            circle(x+21,y+32,radius,fill);
        }
        auto head=[&](float inset,Ink fill){
            dl->PathLineTo({x+inset,y+inset});
            dl->PathBezierCubicCurveTo({x+4,y-3+inset},{x+23-inset,y+10},{x+29-inset,y+15});
            dl->PathBezierCubicCurveTo({x+34-inset,y+20-inset},{x+24,y+21-inset},{x+15,y+22-inset});
            dl->PathBezierCubicCurveTo({x+10,y+28-inset},{x+5+inset,y+37-inset},{x+3+inset,y+29-inset});
            dl->PathBezierCubicCurveTo({x+1+inset,y+22},{x-2+inset,y+4},{x+inset,y+inset});
            dl->_Path.pop_back(); // Last curve ends at the first vertex. The fill closes it.
            dl->PathFillConcave(fill);
        };
        head(0,ink);head(2.6f,rgb(0xe98a20));
        P facet[]={{x+3,y+3},{x+25,y+16},{x+13,y+18},{x+7,y+26}};
        dl->AddConcavePolyFilled(facet,4,gold);
        line(x+5,y+6,x+7,y+18,cream,2);
        circle(x+14,y+19,5.6f,ink);circle(x+14,y+19,4,accent);
        circle(x+13,y+18,1.4f,cream);
    }
    if(player){
        float a=x+50>1440+margin-20?x-25:x+50;
        float b=y+29>900+padY-14?y-15:y+29;
        box(center(a,b,39,23),ink,accent,9);
        text("P"+str(player),a,b,16,accent);
    }
}
// Cache the same artwork as a native cursor so Windows can move it between frames.
namespace nativeCursor {
GLFWcursor *cache[5][4][2]{}, *current=nullptr;
int sizeKey=0;
bool prepared[5][4]{};

void clear(){
    for(auto &seat:cache)for(auto &edge:seat)for(auto &cursor:edge){
        if(cursor)glfwDestroyCursor(cursor);
        cursor=nullptr;
    }
    for(auto &seat:prepared)for(auto &ready:seat)ready=false;
    current=nullptr;
}

GLFWcursor *create(bool question,int player,int edge){
    float factor=sizeKey/8.f;
    int side=int(ceilf((player?82:48)*factor));
    int hx=int(roundf((edge&1?47:8)*factor)),hy=int(roundf((edge&2?29:7)*factor));
    P origin{edge&1?1440+margin:100.f,edge&2?900+padY:100.f};
    ImDrawList art(ui::GetDrawListSharedData());
    art._ResetForNewFrame();
    art.PushTextureID(textures.at("font").id);
    art.PushClipRectFullScreen();
    auto old=dl;
    auto count=labelsOnScreen.size();
    dl=&art;
    draw(origin,question,player);
    dl=old;
    labelsOnScreen.resize(count);

    auto target=LoadRenderTexture(side,side);
    if(!target.id)return nullptr;
    BeginTextureMode(target);
    ClearBackground(BLANK);
    rlDisableBackfaceCulling();
    // Preserve coverage in alpha while compositing the outline and glyphs.
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA,RL_ONE_MINUS_SRC_ALPHA,RL_ONE,RL_ONE_MINUS_SRC_ALPHA,RL_FUNC_ADD,RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    rlSetTexture(textures.at("font").id);
    rlBegin(RL_TRIANGLES);
    for(auto i:art.IdxBuffer){
        const auto &v=art.VtxBuffer[i];
        rlColor4ub(v.col&255,(v.col>>8)&255,(v.col>>16)&255,v.col>>24);
        rlTexCoord2f(v.uv.x,v.uv.y);
        rlVertex2f(hx+(v.pos.x-origin.x)*factor,hy+(v.pos.y-origin.y)*factor);
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlSetTexture(0);
    EndBlendMode();
    rlEnableBackfaceCulling();
    EndTextureMode();
    Image pixels=LoadImageFromTexture(target.texture);
    UnloadRenderTexture(target);
    if(!pixels.data)return nullptr;
    ImageFlipVertical(&pixels);
    GLFWimage image{side,side,(unsigned char*)pixels.data};
    auto handle=glfwCreateCursor(&image,hx,hy);
    UnloadImage(pixels);
    return handle;
}

GLFWcursor *get(bool question,int player){
    int key=clamp(int(roundf(scale*8)),5,20);
    if(key!=sizeKey){clear();sizeKey=key;}
    int edge=player?int(mouse.x+70>1440+margin)+2*int(mouse.y+43>900+padY):0;
    auto &pair=cache[player][edge];
    if(!prepared[player][edge]){
        pair[0]=create(false,player,edge);
        pair[1]=create(true,player,edge);
        prepared[player][edge]=true;
    }
    return pair[question];
}

bool update(bool question,int player){
    auto cursor=padUI::active?nullptr:get(question,player);
    if(!cursor){
        if(!IsCursorHidden())HideCursor();
        return false;
    }
    if(current!=cursor){
        glfwSetCursor(glfwGetCurrentContext(),cursor);
        current=cursor;
    }
    if(IsCursorHidden())ShowCursor();
    return true;
}
}
void finish(){
    if(testing)return;
    bool inside=(padUI::active || IsCursorOnScreen()) && IsWindowFocused();
    publish(inside);
    auto old=dl;dl=ui::GetForegroundDrawList();
    dl->PushClipRect({-margin,-padY},{1440+margin,900+padY},false);
    int local=0;
    if(online()){
        int player=0;
        for(int i=3;i>=0;--i)if(lobby->members[i]){
            ++player;
            if(lobby->members[i]==lobby->self)local=player;
            if(visible(i))draw(peers[i].pos,peers[i].data.style==1,player);
        }
    }
    if(lobby->couch){
        local=4-lobby->seat();
        for(int n=0;n<lobby->couch;n++){
            int d=padUI::joined[n];
            auto &v=padUI::dev[d];
            if(local!=n+1 && v.online && now-v.moved<4.f)draw(v.pos,false,n+1);
        }
        if(!guide && !studio && view==Play && !bagOpen){
            string label="P"+str(local);
            if(game.phase==Path)label+=local==1?"   Choose":"   Vote";
            if(game.phase==Camp)label+="   Rest";
            if(game.phase==Battle && game.actor<4)label="P"+str(4-lobby->controller(game.actor))+"   Turn";
            float sx=game.phase==Shop?965.f:1193.f;
            box(center(sx,48,134,34),ink,gold,10);
            text(label,sx,48,18,gold,125);
        }
    }
    padUI::typePanel();
    if(!nativeCursor::update(inspectHint,local) && inside && !padUI::keyboard)draw(mouse,inspectHint,local);
    dl->PopClipRect();dl=old;
}
}

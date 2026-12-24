#pragma once
// Windows x64 peers. Keep the envelope fixed and encode only fields used by each message.
namespace wire {
struct Stream {
    vector<char> bytes;
    const char *input=nullptr;
    int remaining=0;
    bool ok=true;
    template<class T> void raw(T &v){
        static_assert(is_trivially_copyable_v<T>);
        if(!input){
            auto b=reinterpret_cast<const char*>(&v);
            bytes.insert(bytes.end(),b,b+sizeof(T));
        }else if(remaining<int(sizeof(T)))ok=false;
        else{
            memcpy(&v,input,sizeof(T));
            input+=sizeof(T);remaining-=int(sizeof(T));
        }
    }
    void number(int &v){
        if(!input){
            unsigned n=(unsigned(v)<<1) ^ (v<0?~0u:0u);
            do{
                unsigned char b=(n&127)|(n>127?128:0);
                raw(b);n>>=7;
            }while(n);
        }else{
            unsigned n=0;
            for(int shift=0;shift<=28;shift+=7){
                unsigned char b=0;raw(b);
                if(!ok || (shift==28 && b>15)){ok=false;return;}
                n|=unsigned(b&127)<<shift;
                if(b<128){v=int(n>>1)^-int(n&1);return;}
            }
            ok=false;
        }
    }
    void build(BuildIds &k){
        number(k.animal);number(k.a);number(k.b);number(k.c);number(k.d);
    }
    void packet(Packet &p){
        raw(p.magic);raw(p.version);number(p.type);number(p.revision);
        if(!ok || p.magic!=Packet{}.magic || p.revision<0){ok=false;return;}
        auto &c=p.cmd;
        switch(p.type){
        case Hello: case Shutdown: case CancelReady:break;
        case PreviewKit:
            number(c.i);
            if(!valid(p.members,c.i)){ok=false;return;}
            build(p.builds[c.i]);break;
        case AssignHero:number(c.i);number(c.k);break;
        case Seats:
            raw(p.members);
            for(auto &i:p.assignment)number(i);
            for(auto &i:p.ready)number(i);
            for(auto &k:p.builds)build(k);
            break;
        case Launch:raw(p.seed);[[fallthrough]];
        case Ready:for(auto &k:p.builds)build(k);break;
        case Commit: case Request:{
            number(c.op);number(c.i);number(c.k);number(c.j);
            number(c.x);number(c.y);number(c.r);number(c.amount);
            if(!ok || c.op<Start || c.op>Engrave){ok=false;return;}
            if(c.op==Cast || c.op==Use || c.op==Reroll){
                int n=int(p.placements.size());number(n);
                if(!ok || n<0 || n>64){ok=false;return;}
                if(input)p.placements.resize(n);
                for(auto &s:p.placements){
                    s.op=Slot;number(s.i);number(s.k);number(s.j);
                }
            }
            break;
        }
        default:ok=false;
        }
    }
};
inline vector<char> encode(Packet p){
    Stream s;s.bytes.reserve(96);s.packet(p);
    if(!s.ok)return {};
    return move(s.bytes);
}
inline bool decode(const char *data,int size,Packet &p){
    if(!data || size<=0 || size>4096)return false;
    Stream s;s.input=data;s.remaining=size;
    p=Packet{};s.packet(p);
    return s.ok && !s.remaining;
}
}

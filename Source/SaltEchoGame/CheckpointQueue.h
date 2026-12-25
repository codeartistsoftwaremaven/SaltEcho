#pragma once

// Keep the latest formal checkpoint alive across map switches and previews.
template<class Payload> struct TCheckpointQueue
{
    int Written=-1,Pending=-1;
    double RetryAt=0.;
    Payload Data{};
    bool Dirty() const {return Pending>=0;}
    bool Needs(int Key) const {return Key!=(Dirty()?Pending:Written);}
    void Stage(int Key,const Payload& Value){Pending=Key;Data=Value;}
    template<class Writer> void Flush(double Now,Writer Save){
        if(!Dirty() || Now<RetryAt)return;
        if(!Save(Data)){RetryAt=Now+1.;return;}
        Written=Pending;Pending=-1;Data=Payload{};RetryAt=0.;
    }
};

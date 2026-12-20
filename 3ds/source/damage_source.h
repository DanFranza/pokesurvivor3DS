#pragma once
struct DamageSource {int type=-1,category=1,species=-1;};
struct DamageSourceScope {DamageSource& target;DamageSource previous;DamageSourceScope(DamageSource& state,int type,int cat,int di):target(state),previous(state){target={type,cat,di};}~DamageSourceScope(){target=previous;}};

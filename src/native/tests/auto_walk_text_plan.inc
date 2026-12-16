// Semantic-only fixture adapter: it checks bounded Literal/Concat recipes and
// emits synchronously through the fake output. It provides no queue, worker,
// Native heap, thread, or production latency evidence.
void prepareTextPlan(TextPlan& plan,const char* producer,bool interrupt) {
    plan=TextPlan{};plan.epoch=generation();plan.interrupt=interrupt;
    unsigned i=0;
    if(producer) while(i+1<sizeof(plan.producer) && producer[i]) {plan.producer[i]=producer[i];++i;}
    plan.producer[i]=0;
}
TextRef planLiteral(TextPlan& plan,const wchar_t* value) {
    if(!plan.valid || plan.count>=plan.nodes.size() || !value) {plan.valid=false;return 0;}
    TextPlanNode node;node.offset=plan.used;
    unsigned i=0;
    for(;i<2048 && value[i];++i) {
        if(plan.used+sizeof(wchar_t)>=plan.bytes.size()) {plan.valid=false;return 0;}
        std::memcpy(plan.bytes.data()+plan.used,value+i,sizeof(wchar_t));
        plan.used+=sizeof(wchar_t);node.length+=sizeof(wchar_t);
    }
    if(i==2048 && value[i]) {plan.valid=false;return 0;}
    plan.bytes[plan.used]=0;plan.nodes[plan.count]=node;return ++plan.count;
}
TextRef planConcat(TextPlan& plan,TextRef left,TextRef right) {
    if(!plan.valid || plan.count>=plan.nodes.size() || !left || !right || left>plan.count || right>plan.count) {
        plan.valid=false;return 0;
    }
    TextPlanNode node;node.op=TextPlanOp::Concat;node.left=left;node.right=right;
    plan.nodes[plan.count]=node;return ++plan.count;
}
bool commitTextPlan(const TextPlan& plan) {
    if(!plan.valid || plan.epoch!=generation() || !plan.headline || plan.headline>plan.count ||
        plan.count>plan.nodes.size() || plan.used>plan.bytes.size()) return false;
    std::array<std::wstring,TextPlanNodeLimit> rendered{};
    for(unsigned i=0;i<plan.count;++i) {
        const auto& node=plan.nodes[i];
        if(node.left>i || node.right>i) return false;
        if(node.op==TextPlanOp::Literal) {
            if(node.offset>plan.used || node.length>plan.used-node.offset || node.length%sizeof(wchar_t)) return false;
            rendered[i].resize(node.length/sizeof(wchar_t));
            if(node.length) std::memcpy(rendered[i].data(),plan.bytes.data()+node.offset,node.length);
        } else if(node.op==TextPlanOp::Concat) {
            rendered[i]=(node.left?rendered[node.left-1]:L"")+(node.right?rendered[node.right-1]:L"");
        } else return false;
    }
    return output(rendered[plan.headline-1],plan.interrupt,plan.producer);
}

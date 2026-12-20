    // Physical collision topology and the actual rendered topology can
    // differ. Judge the mapped positions against the same authored render
    // edges and skinned pose used for the existing clothing path.
    static bool PreservesRenderStrain(const Points& initial,const Points& baseline,const Points& candidate,
                                      const std::vector<Layer*>& fabric)
    {
        std::vector<Contacts::Edge> edges;
        for(auto* layer:fabric)for(const auto& face:layer->faces)for(unsigned k=0;k<3;++k)
        {
            const unsigned a=face[k],b=face[(k+1)%3];
            if(a!=b)edges.push_back({min(a,b),max(a,b)});
        }
        std::sort(edges.begin(),edges.end());
        edges.erase(std::unique(edges.begin(),edges.end()),edges.end());
        std::vector<float> before,after;
        before.reserve(edges.size());after.reserve(edges.size());
        for(const auto& e:edges)
        {
            const float length=(initial[e[1]]-initial[e[0]]).GetLength();
            if(length<.00025f)continue;
            const float a=(baseline[e[1]]-baseline[e[0]]).GetLength()/length;
            const float b=(candidate[e[1]]-candidate[e[0]]).GetLength()/length;
            const float previous=max(a,1.f/max(a,1.e-8f));
            const float next=max(b,1.f/max(b,1.e-8f));
            // The per-edge threshold catches regressions hidden by an
            // unchanged aggregate or percentile.
            if((previous<=1.5f && next>1.5f) || (previous>1.5f && next>previous+1.e-4f))return false;
            before.push_back(previous);after.push_back(next);
        }
        if(before.empty())return true;
        const auto p99=[](std::vector<float>& values)
        {
            const double index=double(values.size()-1)*.99;
            const size_t low=size_t(index),high=min(low+1,values.size()-1);
            std::nth_element(values.begin(),values.begin()+low,values.end());
            const float first=values[low];
            const float second=high==low?first:*std::min_element(values.begin()+high,values.end());
            return first+float(index-low)*(second-first);
        };
        return p99(after)<=p99(before)+1.e-6f;
    }

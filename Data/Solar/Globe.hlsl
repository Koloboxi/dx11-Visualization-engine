// Units in this pass are equatorial radii. CPU transforms use double precision.
cbuffer Globe : register(b0) {
    float4 rayRight;  // w = optical center x
    float4 rayUp;     // w = optical center y
    float4 rayFront;  // w = focal length in pixels
    float4 bodyCenter; // w = equatorial/polar radius
    float4 lightDir;  // w = body index
    float4 albedo;    // w = squared ellipsoid distance minus one
    float4 zenith;    // w = atmospheric opacity at the camera
    float4 projection; // x = parallel fraction, y = origin offset in radii per focal length
};
Texture2D earthMap : register(t0);
SamplerState wrapMap : register(s0);

float4 VS(uint id : SV_VertexID) : SV_Position {
    return float4(id == 1 ? 3 : -1, id == 2 ? 3 : -1, 0, 1);
}

float4 PS(float4 screen : SV_Position) : SV_Target {
    float3 pixel=(rayRight.xyz*(screen.x-rayRight.w)+rayUp.xyz*(rayUp.w-screen.y))/rayFront.w;
    float3 ray=normalize(rayFront.xyz+(1-projection.x)*pixel);
    float4 center=bodyCenter;
    center.xyz-=projection.y*pixel;
    float3 stretch=float3(1,1,center.w);
    float3 d=normalize(ray*stretch);
    float3 p=center.xyz*stretch;
    float proj=dot(p,d);
    float3 impact=cross(p,d);
    float distanceTerm=projection.x==0 ? albedo.w : dot(p,p)-1;
    float disc=distanceTerm<1 ? proj*proj-distanceTerm : 1-dot(impact,impact);
    float t=1e20;
    if (disc>=0 && proj>0)
        t=distanceTerm/(proj+sqrt(disc));
    float3 L=lightDir.xyz;
    int body=(int)lightDir.w;

    // Plane coordinates are relative to the Earth centre. Compare its
    // ray hit with the near ellipsoid hit in identical distance units.
    // Clock face in the plane of the observer's geodetic parallel.
    if(body==102) {
        if(abs(ray.z)<1e-7 || zenith.w<1e-6) discard;
        float hit=(center.z+L.z)/ray.z;
        if(hit<=0) discard;
        float r=length(ray.xy*hit-center.xy)/zenith.w;
        if(r>1) discard;
        return float4(.20,.76,.68,.095+.07*smoothstep(.86,1,r));
    }
    if(body>=100) {
        float denom=dot(ray,L);
        if(abs(denom)<1e-7) discard;
        float hit=dot(center.xyz,L)/denom;
        float3 v=ray*hit-center.xyz;
        float edge=max(abs(dot(v,zenith.xyz)),abs(dot(v,cross(L,zenith.xyz))));
        float band=max(fwidth(edge)*1.6,1e-5);
        if(hit<=0 || edge>zenith.w) discard;
        float alpha=lerp(.135,.91,saturate((edge-zenith.w+band)/band));
        if(hit*length(ray*stretch)>t) alpha*=.33;
        return float4(body==100?float3(.22,.71,1):float3(1,.66,.25),alpha);
    }
    if(body==6 && abs(ray.z)>1e-6) {
        float ringT=center.z/ray.z;
        float r=length(ray.xy*ringT-center.xy);
        if(ringT>0 && ringT*length(ray*stretch)<t && r>1.24 && r<2.27 && (r<1.95 || r>2.025)) {
            float stripe=.74+.08*sin(r*110)+.055*sin(r*295);
            return float4(float3(1,.9,.72)*stripe,r<1.52?.25:r<1.95?.93:.70);
        }
    }
    float high=dot(zenith.xyz,ray);
    float sunAlt=dot(zenith.xyz,L);
    float day=smoothstep(-.19,.13,sunAlt);
    float3 sky=lerp(float3(.025,.04,.09),float3(.12,.39,.78),day);
    float3 haze=lerp(float3(.07,.10,.18),float3(.68,.83,.97),day);
    haze+=float3(.46,.13,.025)*exp(-80*sunAlt*sunAlt)*saturate(.6+dot(ray,L));
    sky=lerp(sky,haze,exp(-5*max(0,high)));
    if(t>1e18) {
        if(zenith.w<=0) discard;
        return float4(sky,zenith.w*(.14+.84*day)*(1-smoothstep(.9999,.99999,dot(ray,L))));
    }
    float3 normal=normalize((t*d-p)*stretch);
    float limb=saturate(-dot(ray,normal));
    if(body==0) return float4(float3(1,.77,.39)+float3(0,.19,.38)*sqrt(limb),1);
    float lon=atan2(normal.y,normal.x);
    float lat=asin(clamp(normal.z,-1,1));
    float3 color=albedo.rgb;
    if(body==3) {
        float2 uv=float2(.5+lon/6.283185307,.5-lat/3.141592654);
        color=earthMap.SampleLevel(wrapMap,uv,0).rgb;
    }
    if(body==5 || body==6) {
        float band=lat+.012*sin(6*lon+lat*20);
        color*=.95+.13*sin(band*26)+.05*sin(band*65);
    }
    float lit=dot(normal,L);
    float3 rgb=color*(.115+.96*sqrt(saturate(lit)));
    if(body==3) {
        rgb+=float3(.13,.38,.72)*pow(1-limb,3)*smoothstep(-.25,.25,lit)*(1-zenith.w);
        rgb=lerp(rgb,haze,zenith.w*.82*exp(-24*abs(high)));
    }
    // Local +Y points below the horizon. Fade the ground within the
    // last few kilometres of descent, preserving a visible horizon.
    float cutaway = body==3 ? 1-smoothstep(0,0.0015,albedo.w) : 0;
    return float4(lerp(rgb,float3(.08,.16,.22),cutaway*.76),1-cutaway*.68);
}

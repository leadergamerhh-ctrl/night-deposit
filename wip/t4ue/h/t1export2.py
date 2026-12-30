import sys,os,json
sys.dont_write_bytecode=True; sys.path.insert(0,"/home/user/NickelRain/Content/Python"); import nr_town_check as c
tree,out=sys.argv[1:]; p=c.project(tree); E=c.Engine(p,c.api()); s=p+"/run.py"; open(s,"w").write("import sys\nsys.path.insert(0,%r)\nimport nr_game\nnr_game.run(('town',))\n"%(p+"/Content/Python")); E.run(s)
f=open(out,"w")
for n,a in E.assets.items():
    k=type(a).__name__
    if k=="StaticMesh": f.write("A\t%s\t%s\t%s\n"%(n," ".join("%.4f"%v for v in (*a._v["_lo"],*a._v["_hi"]))," ".join(x._v["imported_material_slot_name"] for x in a._v["static_materials"])))
    elif "Material" in k: f.write("A\t%s\t0 0 0 0 0 0\t\n"%n)
for m,L in E.levels.items():
    f.write("L\t%s\n"%m)
    for a in L:
        k=type(a).__name__; T=[str(t) for t in a._v.get("tags",[])]; at,r,sc=a._v["_at"],a._v["_turn"],a._v["_scale"]; g=lambda o,*k:[o._v.get(q,0.0) for q in k]
        sm=a._v.get("static_mesh_component"); mesh=sm._v["_mesh"]._v["_path"] if sm is not None and "_mesh" in sm._v else ""; li=a._v.get("light_component"); i=li._v.get("intensity",0.0) if li is not None else 0.0
        if "_part" in a._v: mesh=a._v["_part"]._v["_mesh"]._v["_path"]
        f.write("T\t%s\t%s\t%s\t%s\t%s\t%s\n"%(k,a._v.get("_label",""),"|".join(T)," ".join("%.4f"%v for v in (*g(at,"x","y","z"),*g(r,"pitch","yaw","roll"),*g(sc,"x","y","z"))),mesh,i))
        if "_part" in a._v:
            for t in a._v["_part"]._v["_all"]:
                q=t["t"]._v; f.write("C\t%s\t%s\n"%(mesh," ".join("%.4f"%v for v in (*g(q["location"],"x","y","z"),*g(q["rotation"],"pitch","yaw","roll"),*([q["scale"]._v.get(z,1.0) for z in "xyz"] if "scale" in q else (1,1,1))))))
        if k=="NRTownFacts":
            for v in a._v["dry"]: f.write("D\t%f %f %f %f\n"%tuple(g(v,"x","y","z","w")))
            for v in a._v["steam"]: f.write("S\t%f %f %f\n"%tuple(g(v,"x","y","z")))
            f.write("R\t%f %f %f %f %f\n"%(*g(a._v["rail"],"x","y","z","w"),a._v["rail_gap"]))

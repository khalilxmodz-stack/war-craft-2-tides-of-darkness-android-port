#!/usr/bin/env python3
"""Convert all decodable Warcraft II DOS graphics, digital sounds and Smacker tracks."""
from __future__ import annotations
import json, shutil, struct, subprocess, wave, zipfile
from pathlib import Path
from extract_dosbox_assets import WarArchive, read_palette, to_rgba, write_w2sp, decode_tileset, choose_terrain_tiles

def decode_grp_complete(data: bytes):
    if len(data)<6: raise ValueError("short GRP")
    count,cw,ch=struct.unpack_from("<HHH",data)
    if not (1<=count<=512 and 1<=cw<=1024 and 1<=ch<=1024 and 6+count*8<=len(data)):
        raise ValueError("invalid GRP header")
    frames=[]
    for fi in range(count):
        xo,yo,w,h,encoded=struct.unpack_from("<BBBBI",data,6+fi*8)
        if encoded&0x80000000: w+=256
        off=encoded&0x7fffffff
        if not (0<w<=cw and 0<h<=ch): raise ValueError(f"frame {fi}: invalid dimensions")
        result=None; errors=[]
        for rows in (off,off-6):
            if rows<6+count*8 or rows+h*2>len(data): continue
            pix=bytearray([255])*(w*h)
            try:
                for y in range(h):
                    rel=struct.unpack_from("<H",data,rows+y*2)[0]
                    cur,x=rows+rel,0
                    if cur<rows+h*2 or cur>=len(data): raise ValueError("row offset")
                    while x<w:
                        if cur>=len(data): raise ValueError("truncated row")
                        ctl=data[cur];cur+=1
                        if ctl&0x80:
                            run=ctl&0x7f
                            if not run: raise ValueError("zero transparent run")
                            x+=min(run,w-x)
                        elif ctl&0x40:
                            run=ctl&0x3f
                            if not run or cur>=len(data): raise ValueError("bad repeat")
                            value=data[cur];cur+=1;run=min(run,w-x)
                            pix[y*w+x:y*w+x+run]=bytes([value])*run;x+=run
                        else:
                            run=ctl&0x3f
                            if not run or cur+run>len(data): raise ValueError("bad literal")
                            run=min(run,w-x);pix[y*w+x:y*w+x+run]=data[cur:cur+run]
                            cur+=run;x+=run
                result=bytes(pix);break
            except (ValueError,struct.error) as exc: errors.append(str(exc))
        if result is None: raise ValueError(f"frame {fi}: {errors[-1] if errors else 'bad row table'}")
        frames.append((xo,yo,w,h,result))
    return cw,ch,frames

def convert_all(source: Path, output: Path):
    output.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(source) as z:
        members={Path(n).name.upper():n for n in z.namelist() if not n.endswith("/")}
        required=("MAINDAT.WAR","REZDAT.WAR","SFXDAT.SUD","SNDDAT.WAR")
        missing=[n for n in required if n not in members]
        if missing: raise ValueError("Missing archives: "+", ".join(missing))
        main=WarArchive.parse(z.read(members["MAINDAT.WAR"]))
        palette_id,palette=read_palette(main)
        manifest={"format_version":2,"source_archive":source.name,"palette_entry":palette_id,
                  "graphics":[],"tiles":[],"audio":[],"videos":[],"unconverted_grp_candidates":[]}
        sprites=output/"sprites";sprites.mkdir(parents=True,exist_ok=True)
        for archive_name in ("MAINDAT.WAR","REZDAT.WAR"):
            archive=WarArchive.parse(z.read(members[archive_name]))
            for index in range(len(archive.offsets)):
                try: payload=archive.entry(index)
                except (ValueError,IndexError): continue
                if len(payload)<6: continue
                count,cw,ch=struct.unpack_from("<HHH",payload)
                if not (1<=count<=512 and 1<=cw<=1024 and 1<=ch<=1024 and 6+count*8<=len(payload)): continue
                try: canvas_w,canvas_h,frames=decode_grp_complete(payload)
                except ValueError as exc:
                    raw_dir=output/"unconverted";raw_dir.mkdir(parents=True,exist_ok=True)
                    raw_name=f"{Path(archive_name).stem.lower()}_{index:03d}.bin"
                    (raw_dir/raw_name).write_bytes(payload)
                    manifest["unconverted_grp_candidates"].append({"archive":archive_name,"entry":index,
                        "reason":str(exc),"raw_file":f"unconverted/{raw_name}"})
                    continue
                key=f"{Path(archive_name).stem.lower()}_{index:03d}"
                for fi,(x,y,w,h,indices) in enumerate(frames):
                    write_w2sp(sprites/f"{key}_{fi:03d}.w2sp",w,h,canvas_w,canvas_h,x,y,to_rgba(indices,palette,"orc" if index in {46,48,50,52,54,135,137,143,161,170} else "human"))
                manifest["graphics"].append({"archive":archive_name,"entry":index,"key":key,
                    "canvas":[canvas_w,canvas_h],"frames":len(frames),"first_file":f"sprites/{key}_000.w2sp"})
        # Existing renderer key aliases, retaining every available frame.
        aliases={"worker_human":47,"worker_orc":48,"soldier_human":45,"soldier_orc":46,
          "archer_human":53,"archer_orc":54,"siege_human":49,"siege_orc":50,"scout_human":51,
          "scout_orc":52,"farm_human":134,"farm_orc":135,"barracks_human":136,"barracks_orc":137,
          "guardtower_human":169,"guardtower_orc":170,"townhall_human":142,"townhall_orc":143,
          "techcenter_human":160,"techcenter_orc":161,"wall":273}
        groups={g["entry"]:g for g in manifest["graphics"] if g["archive"]=="MAINDAT.WAR"}
        for alias,entry in aliases.items():
            group=groups.get(entry)
            if not group: continue
            for fi in range(group["frames"]):
                src=sprites/f'{group["key"]}_{fi:03d}.w2sp'
                if src.exists(): shutil.copyfile(src,sprites/f"{alias}_{fi:02d}.w2sp")
        # Export every decoded 32x32 mega-tile and the six named terrain shortcuts.
        tiles=decode_tileset(main,palette,palette_id);tile_dir=output/"tiles";tile_dir.mkdir(parents=True,exist_ok=True)
        for tile_id,_,pixels in tiles:
            name=f"tile_{tile_id:04d}.w2sp"
            write_w2sp(tile_dir/name,32,32,32,32,0,0,pixels)
            manifest["tiles"].append({"tile_id":tile_id,"file":f"tiles/{name}"})
        for name,(tile_id,pixels) in choose_terrain_tiles(tiles).items():
            write_w2sp(tile_dir/f"terrain_{name}.w2sp",32,32,32,32,0,0,pixels)
            manifest.setdefault("terrain_shortcuts",{})[name]=tile_id
        # Digital effects and speech are already RIFF/WAVE resources in these archives.
        for archive_name in ("SFXDAT.SUD","SNDDAT.WAR"):
            archive=WarArchive.parse(z.read(members[archive_name]))
            audio_dir=output/"audio";audio_dir.mkdir(parents=True,exist_ok=True)
            for i in range(len(archive.offsets)):
                try: payload=archive.entry(i)
                except (ValueError,IndexError): continue
                if not (payload.startswith(b"RIFF") and payload[8:12]==b"WAVE"): continue
                name=f"{Path(archive_name).stem.lower()}_{i:03d}.wav";target=audio_dir/name
                target.write_bytes(payload)
                try:
                    with wave.open(str(target),"rb") as wav:
                        info={"channels":wav.getnchannels(),"sample_rate":wav.getframerate(),
                              "sample_width":wav.getsampwidth(),"frames":wav.getnframes()}
                except wave.Error as exc: info={"validation_error":str(exc)}
                manifest["audio"].append({"archive":archive_name,"entry":i,"file":f"audio/{name}",**info})
        # Extract Smacker videos and their soundtracks from the main and movie archives.
        for archive_name in ("MAINDAT.WAR","MUDDAT.CUD"):
            archive=WarArchive.parse(z.read(members[archive_name]))
            for i in range(len(archive.offsets)):
                try: payload=archive.entry(i)
                except (ValueError,IndexError): continue
                if not payload.startswith(b"SMK2"): continue
                video_dir=output/"video";audio_dir=output/"audio"
                video_dir.mkdir(parents=True,exist_ok=True);audio_dir.mkdir(parents=True,exist_ok=True)
                name=f"{Path(archive_name).stem.lower()}_{i:03d}.smk";smk=video_dir/name;smk.write_bytes(payload)
                item={"file":f"video/{name}","format":"SMK2"}
                ffmpeg=shutil.which("ffmpeg")
                if ffmpeg:
                    mp4=video_dir/(smk.stem+".mp4");wav=audio_dir/(smk.stem+"_audio.wav")
                    v=subprocess.run([ffmpeg,"-y","-v","error","-i",str(smk),"-an","-c:v","mpeg4","-q:v","4",str(mp4)],capture_output=True,text=True)
                    a=subprocess.run([ffmpeg,"-y","-v","error","-i",str(smk),"-vn","-c:a","pcm_s16le",str(wav)],capture_output=True,text=True)
                    if v.returncode==0:item["mp4"]=f"video/{mp4.name}"
                    else:item["video_error"]=v.stderr[-400:]
                    if a.returncode==0:
                        item["audio"]=f"audio/{wav.name}"
                        manifest["audio"].append({"archive":name,"file":item["audio"],"source":"Smacker audio"})
                    else:item["audio_error"]=a.stderr[-400:]
                else:item["conversion"]="ffmpeg unavailable; original SMK2 preserved"
                manifest["videos"].append(item)
        manifest["summary"]={"sprite_groups":len(manifest["graphics"]),
          "sprite_frames":sum(g["frames"] for g in manifest["graphics"]),
          "terrain_tiles":len(manifest["tiles"]),"wav_files":len(manifest["audio"]),
          "videos":len(manifest["videos"]),
          "unconverted_grp_candidates":len(manifest["unconverted_grp_candidates"])}
        (output/"asset_manifest.json").write_text(json.dumps(manifest,indent=2),encoding="utf-8")
        return manifest

if __name__=="__main__":
    import argparse
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("source",type=Path);p.add_argument("output",type=Path);a=p.parse_args()
    print(json.dumps(convert_all(a.source,a.output)["summary"],indent=2))

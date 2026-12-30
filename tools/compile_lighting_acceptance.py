# SPDX-FileCopyrightText: 2026 Vallemoss
# SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
# See LICENSE for local-use permissions and redistribution restrictions.
"""Build a common external harness against existing clean engine objects, without editing its checkout."""
import argparse,json,subprocess,hashlib,re
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument("--engine",required=True);p.add_argument("--build",required=True);p.add_argument("--output",required=True);p.add_argument("--current",action="store_true");a=p.parse_args()
engine=Path(a.engine).resolve();build=Path(a.build).resolve();out=Path(a.output).resolve();out.mkdir(parents=True,exist_ok=True)
harness=(Path(__file__).parent / "probes" / "lighting_acceptance.cpp").resolve();obj=out/"acceptance.obj";exe=out/"lighting_acceptance.exe"
entries=json.loads((build/"compile_commands.json").read_text());entry=next(e for e in entries if e["file"].replace("\\","/").endswith("tests/gpu/torch_gpu_tests.cpp"))
command=entry["command"];command=re.sub(r" -o .*? -c "," -o "+obj.as_posix()+" -c ",command);command=command[:command.rfind(" -c ")+4]+harness.as_posix();command+=(" -DACCEPTANCE_CURRENT" if a.current else "")
subprocess.run(command,cwd=build,shell=True,check=True)
lines=subprocess.check_output(["ninja","-C",str(build),"-t","commands","torch_gpu_tests"],text=True).splitlines();link=next(line for line in reversed(lines) if " -o torch_gpu_tests.exe" in line)
link=re.sub(r"\S*tests/gpu/[^ ]+\.cpp\.obj", "",link);link=link.replace(" -o torch_gpu_tests.exe"," "+obj.as_posix()+" -o "+exe.as_posix());subprocess.run(link,cwd=build,shell=True,check=True)
sha=lambda path:hashlib.sha256(path.read_bytes()).hexdigest()
metadata={"engine_revision":subprocess.check_output(["git","rev-parse","HEAD"],cwd=engine,text=True).strip(),"engine_status":subprocess.check_output(["git","status","--porcelain"],cwd=engine,text=True).strip()or"clean","build_info":(build/"generated/BuildInfo.hpp").read_text(),"harness_sha256":sha(harness),"executable_sha256":sha(exe),"compile_command":command,"link_command":link,"assets":{str(f.relative_to(engine)):sha(f)for f in (engine/"assets").rglob("*.png")},"toolchain":subprocess.check_output(["g++","--version"],text=True),"environment_limit":"Other user applications remain open; no other agent builds/renders requested during capture."}
(out/"provenance.json").write_text(json.dumps(metadata,indent=2)+"\n")

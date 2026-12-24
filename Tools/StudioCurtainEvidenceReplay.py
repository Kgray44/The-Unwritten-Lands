"""Re-audit exact actual c5bb Studio curtain native evidence without native rerun.
The actual failed wrapper receipt remains untouched; only preidentified loading
card duplicate exception is introduced by the amended parser. All other actual
gameplay, art, terrain and PNG gates run again.
"""
import json
from pathlib import Path
from StudioNative import inspect
from StudioProject import ROOT,sha,regular
def main():
    source='c5bb4106e2ad13906735a786fa6acb811e032d4c'
    tag='c5bb4106-dense-layered2'
    receipt=regular(ROOT,ROOT/'Evidence'/f'studio-native-{tag}-result.json')
    log=regular(ROOT,ROOT/'Evidence'/f'studio-native-{tag}-Game.log')
    build=regular(ROOT,ROOT/'Evidence'/f'studio-native-{tag}-Editor.log')
    pins=('d7fb3663a35c03f7f55f9b84a6589988efd96376deeeb13bd3c9bbffcca5712a','e85dcdf7d5c8bde177a9dece0b19c212141aae0395d8283d6522cf0fc7f9d58e','7648c462860d00d440403ecd98a02751aaeea82505f4c3041af1058a9c93f473')
    if tuple(map(sha,(receipt,log,build)))!=pins:raise RuntimeError('Actual evidence hashes changed')
    old=json.loads(receipt.read_text())
    if old['source']!=source or old['status']!='FAIL' or old['error']!='Duplicate native frames' or old['editor_exit']!=0 or old['game_exit']!=0 or not old['curtain_review'] or old['ground_profile']!='height_blend' or 'Result: Succeeded' not in build.read_text(errors='replace'):
        raise RuntimeError('Exact actual terminal compile and game evidence required')
    profile=ROOT/'Tests'/('WayfinderTest-Studio-'+tag)
    replay=inspect(log,profile,source,'dense-layered2',0,True,True)
    if not replay['identical_opaque_cold_curtain']:raise RuntimeError('Actual known duplicate identity not reproduced')
    result=ROOT/'Evidence'/f'studio-native-{tag}-replay-result.json'
    out={**old,**replay,'original_wrapper_status':'FAIL','original_wrapper_error':old['error'],'original_result_sha256':pins[0],'actual_game_log_sha256':pins[1],'actual_editor_log_sha256':pins[2],'offline_reaudit_only':True}
    out.pop('error',None)
    with result.open('x',encoding='utf8',newline='\n') as f:json.dump(out,f,indent=2)
    print(json.dumps({'status':out['status'],'actual_ground':out['native_art']['ground_projected_envelope'],'sha256':sha(result),'file':str(result)},indent=2))
if __name__=='__main__':main()

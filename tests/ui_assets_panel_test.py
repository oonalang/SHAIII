#!/usr/bin/env python3
from pathlib import Path
import argparse, http.client, json, os, re, shutil, socket, subprocess, tempfile, time, urllib.parse

parser=argparse.ArgumentParser()
parser.add_argument('--php',required=True)
args=parser.parse_args()
source=Path(__file__).resolve().parents[1]/'server/license'
with tempfile.TemporaryDirectory(prefix='shaiii-assets-panel-') as directory:
    root=Path(directory)
    for name in ['ui-assets-lib.php','ui-assets.php','ui-assets-admin.php']:
        shutil.copyfile(source/name,root/name)
    (root/'data').mkdir();(root/'sessions').mkdir()
    original=b'{"existing-license":"preserved"}\n';(root/'data/keys.json').write_bytes(original)
    digest=subprocess.check_output([args.php,'-n','-r',"echo password_hash('fixture-password', PASSWORD_DEFAULT);"]).decode()
    (root/'config.php').write_text("<?php return ['admin_user'=>'fixture-admin','admin_hash'=>"+repr(digest)+",'store'=>__DIR__.'/data/keys.json'];")
    with socket.socket() as sock:sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
    log=(root/'server.log').open('wb')
    server=subprocess.Popen([args.php,'-n','-d','session.save_path='+str(root/'sessions'),'-S',f'127.0.0.1:{port}','-t',str(root)],stdout=log,stderr=log)
    cookies={}
    def request(path,values=None):
        connection=http.client.HTTPConnection('127.0.0.1',port,timeout=5)
        connection.request('POST' if values is not None else 'GET',path,urllib.parse.urlencode(values or {}),
            {'Cookie':'; '.join(k+'='+v for k,v in cookies.items()),'Content-Type':'application/x-www-form-urlencoded'})
        response=connection.getresponse();data=response.read().decode();status=response.status
        for k,v in response.getheaders():
            if k.lower()=='set-cookie':key,value=v.split(';')[0].split('=',1);cookies[key]=value
        connection.close();return status,data
    try:
        for _ in range(60):
            try:status,body=request('/ui-assets.php');break
            except OSError:time.sleep(.05)
        assert status==200 and json.loads(body)['brand_label']=='EXTREME'
        assert request('/ui-assets.php',{'action':'save'})[0]==405
        status,body=request('/ui-assets-admin.php');assert status==200 and 'Sign in' in body
        csrf=re.search(r'name="csrf" value="([a-f0-9]+)"',body).group(1)
        assert request('/ui-assets-admin.php',{'action':'save','csrf':csrf})[0]==401
        assert request('/ui-assets-admin.php',{'action':'save','csrf':'bad'})[0]==403
        assert request('/ui-assets-admin.php',{'action':'login','csrf':csrf,'user':'fixture-admin','pass':'fixture-password'})[0]==303
        status,body=request('/ui-assets-admin.php');assert status==200 and 'Menu logo video' in body
        values=dict(action='save',csrf=csrf,use_launcher_video='on',logo_video_url='',logo_image_url='https://cdn.example.com/logo.png',brand_logo_url='',brand_label='EXTREME')
        status,body=request('/ui-assets-admin.php',values);assert status==200 and 'Asset links saved' in body
        data=json.loads(request('/ui-assets.php')[1]);assert data['use_launcher_video'] is True and data['logo_image_url'].endswith('logo.png')
        previous=(root/'data/ui-assets.json').read_bytes()
        for bad in ['http://example.com/video.mp4','https://u:p@example.com/video.mp4','https://example.com:443/video.mp4','https://example.com/video.mp4#x','https://example.com/watch.html']:
            values['logo_video_url']=bad
            assert request('/ui-assets-admin.php',values)[0]==200
            assert (root/'data/ui-assets.json').read_bytes()==previous
        values['logo_video_url']='https://i.imgur.com/mlqmE7H.mp4';values.pop('use_launcher_video')
        assert 'Asset links saved' in request('/ui-assets-admin.php',values)[1]
        data=json.loads(request('/ui-assets.php')[1]);assert data['use_launcher_video'] is False and data['logo_video_url'].endswith('mlqmE7H.mp4')
        values['brand_label']='<script>alert(1)</script>'
        assert 'Asset links saved' not in request('/ui-assets-admin.php',values)[1]
        assert (root/'data/keys.json').read_bytes()==original
        print('Asset panel: existing admin authentication, CSRF, read-only manifest, launcher/custom video, URL validation, atomic saves, escaped labels and preserved license data passed')
    finally:
        server.terminate();server.wait(timeout=5);log.close()

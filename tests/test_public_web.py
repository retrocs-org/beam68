#!/usr/bin/env python3
"""Render PHP pages and verify navigation, local assets and screenshot metadata."""
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import urlsplit
import json,struct,subprocess,os,shutil,tempfile,re
ROOT=Path(__file__).resolve().parents[1];WEB=ROOT/'public-web'
PHP=os.environ.get('BEAM68_PHP') or shutil.which('php')
assert PHP,'Install PHP CLI or set BEAM68_PHP to run the website checks'
for path in WEB.rglob('*.php'):
    subprocess.run([PHP,'-n','-l',str(path)],check=True,capture_output=True)
class SiteParser(HTMLParser):
    def __init__(self):
        super().__init__();self.links=[];self.assets=[];self.anchors=set();self.tags=set();self.images=[];self.canonical=[];self.current=[]
    def handle_starttag(self,tag,attrs):
        self.tags.add(tag);a=dict(attrs)
        assert not any(k.lower().startswith('on') for k in a),'Unexpected inline event handler'
        if 'id' in a:self.anchors.add(a['id'])
        if tag=='a' and 'href' in a:self.links.append(a['href'])
        if a.get('aria-current')=='page':self.current.append(a.get('href'))
        if tag=='img':self.images.append(a)
        if tag=='link':
            if a.get('rel')=='canonical':self.canonical.append(a.get('href'))
            else:
                assert a.get('rel')=='stylesheet' and a.get('href')=='site.css'
                self.assets.append(a['href'])
pages={};rendered={}
fixture=json.loads((ROOT/'tests/fixtures/github-release.json').read_text())
fixture=json.loads(json.dumps(fixture).replace('0.1','0.2'))
fixture_file=tempfile.NamedTemporaryFile(mode='w',suffix='.json')
json.dump(fixture,fixture_file);fixture_file.flush()
render_env=dict(os.environ,BEAM68_WEB_RELEASE_FIXTURE=fixture_file.name)
for name in ('index.php','screenshots.php','get.php','developers.php','source.php','marketplace.php'):
    result=subprocess.run([PHP,'-n','-d','display_errors=stderr',str(WEB/name)],check=True,capture_output=True,env=render_env)
    assert not result.stderr,result.stderr.decode()
    raw=result.stdout;assert raw.lower().startswith(b'<!doctype html>') and len(raw)<32000,name
    assert b'<?php' not in raw and b'javascript:' not in raw.lower(),name
    assert b'width=device-width' in raw,name
    parser=SiteParser();parser.feed(raw.decode('utf-8'));pages[name]=parser;rendered[name]=raw
    assert not ({'script','style','iframe','canvas','video','object','embed','table','font'}&parser.tags),name
    assert {'header','main','footer','nav'}<=parser.tags,name
    expected='https://beam68.retrocs.org/'+('' if name=='index.php' else name)
    assert parser.canonical==[expected] and parser.current==[name],name
    if name not in ('index.php','screenshots.php'):assert b'https://github.com/retrocs-org/beam68' in raw,name
    assert b'BitSkim' not in raw and b'bitskim.' not in raw,name
for name,parser in pages.items():
    for href in parser.links+parser.assets:
        url=urlsplit(href)
        if url.scheme or url.netloc:
            assert url.scheme=='https' and url.netloc in ('beam68.retrocs.org','github.com'),href
            if url.netloc=='github.com':assert url.path == '/retrocs-org/beam68' or url.path.startswith('/retrocs-org/beam68/')
            for prefix in ('/retrocs-org/beam68/blob/main/','/retrocs-org/beam68/tree/main/'):
                if url.netloc=='github.com' and url.path.startswith(prefix):
                    relative=url.path[len(prefix):]
                    exact={p.relative_to(ROOT).as_posix() for p in ROOT.rglob('*')}
                    assert relative in exact, 'Missing or incorrectly capitalized repository link: '+href
            continue
        target=url.path or name
        assert (WEB/target).is_file(),href
        if url.fragment:assert url.fragment in pages[target].anchors,href
    for img in parser.images:
        src=img.get('src','');assert src and not urlsplit(src).scheme,src
        data=(WEB/src).read_bytes()
        assert img.get('alt') and img.get('width') and img.get('height'),src
        assert struct.unpack('>II',data[16:24])==(int(img['width']),int(img['height'])),src
        assert len(data)<64000,src
for shot in json.loads((WEB/'images/screenshots.json').read_text()):
    data=(WEB/'images'/shot['file']).read_bytes()
    assert data[:8]==b'\x89PNG\r\n\x1a\n'
    assert struct.unpack('>II',data[16:24])==(shot['width'],shot['height'])
    assert shot['provenance']
    if shot.get('build_sha256'):
        record_file=shot.get('build_record','capture-build.json')
        assert record_file in ('capture-build.json','capture-build-0.2.json')
        record=json.loads((WEB/'images'/record_file).read_text())
        assert record['binaries'][shot['app']]==shot['build_sha256']
# Captions and other inventory text are escaped at the shared output boundary.
include=json.dumps(str(WEB/'includes/site.php'))
probe="define('BEAM68_PAGE',true); require "+include+"; echo escape('<tag>\"&');"
assert subprocess.check_output([PHP,'-n','-r',probe])==b'&lt;tag&gt;&quot;&amp;'
assert subprocess.check_output([PHP,'-n',str(WEB/'includes/site.php')])==b''
assert subprocess.check_output([PHP,'-n',str(WEB/'includes/github-releases.php')])==b''
assert subprocess.check_output([PHP,'-n',str(WEB/'download.php')])==b''
css=(WEB/'site.css').read_text()
assert '@media' in css and 'prefers-reduced-motion' in css and ':focus-visible' in css
assert '@import' not in css and 'url(' not in css
assert len(css)<24000
assert not list(WEB.rglob('*.zip')) and not list(WEB.glob('*.html'))
assert not (WEB/'downloads').exists()
assert b'Download' in rendered['index.php']
assert b'Awaiting publication' not in rendered['get.php']
assert b'Get Beam68' in rendered['get.php']
assert b'Latest release' in rendered['get.php']
assert b'0.2' in rendered['get.php']
assert b'Beam68 takes care of finding it' not in rendered['index.php']
assert b'/releases/download/0.2/Beam68-0.2.lha' in rendered['get.php']
assert b'/releases/download/0.2/Beam68-0.2-plugin-sdk.zip' in rendered['get.php']
assert b'/blob/main/sdk/README.md' in rendered['developers.php']
assert b'Release status' not in rendered['index.php']
assert b'class="nav-source"' not in rendered['get.php']
catalog=json.loads((WEB/'includes/marketplace.json').read_text())
assert len(catalog['plugins'])==19 and len(catalog['themes'])==4
for item in catalog['plugins']+catalog['themes']:
    assert (ROOT/item['path']).exists()
assert {x['path'] for x in catalog['plugins']}=={str(p.parent.relative_to(ROOT)) for p in (ROOT/'Plugins').glob('*/*.plugin')}
aminet=next(x for x in catalog['plugins'] if x['NAME']=='Aminet Browser')
assert aminet['default_enabled'] is False and aminet['introduced']=='0.2'
assert (ROOT/'VERSION').read_text().strip().encode() in rendered['index.php'] and b'19' in rendered['index.php']
assert all(x['NAME'].encode() in rendered['marketplace.php'] for x in catalog['plugins'])
assert b'Aminet asks before downloading' in rendered['index.php']
# Published website copy is independent of the next development version.
assert (ROOT/'VERSION').read_text('ascii').strip()==re.search(
    r'^#define BEAM68_VERSION "([^"]+)"',
    (ROOT/'include/beam.h').read_text(),re.M).group(1)
print('PASS: PHP syntax/rendering, escaping, navigation, local CSS and screenshot metadata')

# Public plugin metadata reflects the independent manifests and actual defaults.
essential={'Calc','Clock','Memory','FileFinder','SystemCommands','DosTools'}
for plugin in catalog['plugins']:
    folder=ROOT/plugin['path']
    manifest=(folder/(folder.name+'.plugin')).read_text()
    assert 'PLUGIN_VERSION='+plugin['version']+'\n' in manifest
    assert plugin['default_enabled']==(folder.name in essential)
assert b'Application shortcuts' in rendered['index.php']
assert b'Nine sections' not in rendered['index.php']
assert b'About Beam68' not in rendered['screenshots.php']
assert b'Inside Beam68 0.2' not in rendered['screenshots.php']
assert b'0.2 views' not in rendered['screenshots.php']

assert b'Earlier versions &amp; additional themes' not in rendered['screenshots.php']
assert all(shot.get('version')=='0.2' for shot in json.loads((WEB/'images/screenshots.json').read_text()))
assert rendered['index.php'].count(b'<details>')>=25
for question in (b'Can I save and edit a local search?', b'Can I inspect a result before opening it?',
                 b'Can Beam68 send desktop notifications?', b'What if an update is interrupted?'):
    assert question in rendered['index.php']
assert b'wiki:Amiga' in rendered['index.php'] and b'whd:enigma' in rendered['index.php']

assert not any('about' in shot['file'] for shot in json.loads((WEB/'images/screenshots.json').read_text()))
assert 'Search Wikipedia'.encode() in rendered['screenshots.php']
assert 'Read article summaries'.encode() in rendered['screenshots.php']
assert b'0.2' not in rendered['screenshots.php'].split(b'<main id="main"')[1].split(b'</main>')[0]

plugin_section=rendered['marketplace.php'].split(b'<section id="plugins"',1)[1].split(b'<section id="themes"',1)[0]
assert b'Off by default' not in plugin_section and b'On by default' not in plugin_section
assert b'Documentation' not in plugin_section and b'<code>' not in plugin_section
assert b'rexx:list' not in plugin_section and b'<a ' not in plugin_section

assert "What’s new in 0.2".encode() not in rendered['index.php']
assert b'/releases/tag/0.2' not in rendered['index.php']

# Release copy remains independent of the latest published assets.
assert b'In development' not in rendered['index.php']
assert b'source' in rendered['get.php'] and b'published stable packages' in rendered['get.php']
assert b'source' in rendered['marketplace.php']
for label in (b'Keep useful searches close', b'Home Assistant with AmiHASS',
              b'Can I stop an index scan?', b'Can I restore a plugin',
              b'What happens when I import a plugin?', b'View readme'):
    assert label in rendered['index.php'],label
assert b'SYSTEM integrations do not offer automatic typing previews' in rendered['developers.php']
assert b'0.4 installation was upgraded to 0.5' in rendered['source.php']
assert b'release02-general.png' not in rendered['screenshots.php']
clock=next(x for x in catalog['plugins'] if x['NAME']=='Clock')
assert 'date' not in clock['DESCRIPTION'].lower()
assert next(x for x in catalog['plugins'] if x['NAME']=='Wikipedia')['introduced']=='0.3'

# Footer follows the public release fixture, independently of the source version.
for name,raw in rendered.items():
    footer=raw.split(b'<footer ',1)[1]
    assert 'Beam68 0.2 · Classic AmigaOS'.encode() in footer,name
    assert ('Beam68 '+(ROOT/'VERSION').read_text().strip()+' · Classic AmigaOS').encode() not in footer,name
with tempfile.NamedTemporaryFile(mode='w',suffix='.json') as unavailable:
    unavailable.write('null');unavailable.flush()
    env=dict(os.environ,BEAM68_WEB_RELEASE_FIXTURE=unavailable.name)
    result=subprocess.run([PHP,'-n',str(WEB/'index.php')],check=True,capture_output=True,env=env)
    assert not result.stderr
    footer=result.stdout.split(b'<footer ',1)[1]
    assert 'Beam68 · Classic AmigaOS'.encode() in footer
    assert ('Beam68 '+(ROOT/'VERSION').read_text().strip()).encode() not in footer
assert b'remaining-time feedback' in plugin_section
assert b'optional searchable session history' in plugin_section
assert b'HippoPlayer, AmigaAMP and EaglePlayer 2' in plugin_section
print('PASS: release-derived footer, unavailable-release fallback and current plugin descriptions')

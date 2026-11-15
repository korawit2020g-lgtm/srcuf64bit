from pathlib import Path
import shutil,re,xml.etree.ElementTree as ET
root=Path(r'F:\srcuf64bit'); backup=root/'change-reviews/GMConsole-Control-20261101-01/RootBackup'
cpp=['RanLifeGMEventAgent.cpp','RanLifeGMEventField.cpp','RanLifeGMGuildAgent.cpp','RanLifeGMGuildField.cpp']
headers=['RanLifeGMControlPolicy.h','RanLifeGMControlMessages.h','RanLifeGMEvent.h','RanLifeGMEventPolicy.h','RanLifeGMGuildControl.h']
for filename in ('Lib_Client.vcxproj','Lib_Client.vcproj'):
    path=root/'Lib_Client'/filename; dest=backup/'Lib_Client'/filename
    assert not dest.exists(); dest.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(path,dest)
    data=path.read_bytes(); newline='\r\n' if b'\r\n' in data else '\n'
    if filename.endswith('.vcxproj'):
        lines=['  <ItemGroup Label="GMControl-20261101">']
        for f in cpp:
            lines += ['    <ClCompile Include="G-Logic\\RanLife\\'+f+'">',
                      '      <MultiProcessorCompilation>false</MultiProcessorCompilation>',
                      '      <ExceptionHandling>Sync</ExceptionHandling>','    </ClCompile>']
        for f in headers: lines.append('    <ClInclude Include="G-Logic\\RanLife\\'+f+'" />')
        lines += ['  </ItemGroup>','</Project>']
        old=b'</Project>'; replacement=newline.join(lines).encode('ascii')
    else:
        lines=['\t\t<Filter Name="GMControl">']
        for f in cpp+headers: lines.append('\t\t\t<File RelativePath=".\\G-Logic\\RanLife\\'+f+'"></File>')
        lines+=['\t\t</Filter>','\t</Files>']
        old=b'\t</Files>'; replacement=newline.join(lines).encode('ascii')
    assert data.count(old)==1; path.write_bytes(data.replace(old,replacement))
    # Legacy VC7 projects declare a multibyte code page unsupported by Expat.
    # Decode losslessly for structural validation; never rewrite that encoding.
    ET.fromstring(re.sub(r'<\?xml[^?]*\?>','',path.read_bytes().decode('latin1'),count=1))
print('Registered 4 native control sources and 5 headers in modern/legacy projects')

import os

script_dir = os.path.dirname(os.path.abspath(__file__))
p = os.path.join(script_dir, 'Kostur.vcxproj')

with open(p, 'r', encoding='utf-8') as f:
    c = f.read()

# Remove old source files
c = c.replace('    <ClCompile Include="Source\\Ingredient.cpp" />\n', '')
c = c.replace('    <ClCompile Include="Source\\Main.cpp" />\n', '')
c = c.replace('    <ClCompile Include="Source\\Patty.cpp" />\n', '')
c = c.replace('    <ClCompile Include="Source\\Stove.cpp" />\n', '')
c = c.replace('    <ClCompile Include="Source\\Table.cpp" />\n', '')

# Remove old headers
c = c.replace('    <ClInclude Include="Header\\Ingredient.h" />\n', '')
c = c.replace('    <ClInclude Include="Header\\Patty.h" />\n', '')
c = c.replace('    <ClInclude Include="Header\\Stove.h" />\n', '')
c = c.replace('    <ClInclude Include="Header\\Table.h" />\n', '')

# Remove fix_vcxproj.py reference
c = c.replace('    <None Include="fix_vcxproj.py" />\n', '')

with open(p, 'w', encoding='utf-8') as f:
    f.write(c)

print('vcxproj updated successfully')

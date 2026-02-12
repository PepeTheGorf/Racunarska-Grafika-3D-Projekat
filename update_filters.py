import os

script_dir = os.path.dirname(os.path.abspath(__file__))
p = os.path.join(script_dir, 'Kostur.vcxproj.filters')

with open(p, 'r', encoding='utf-8') as f:
    c = f.read()

# Remove old source file references from filters
for old in ['Source\\Main.cpp', 'Source\\Patty.cpp', 'Source\\Stove.cpp', 
            'Source\\Table.cpp', 'Source\\Ingredient.cpp']:
    block = '    <ClCompile Include="' + old + '">\n      <Filter>Source Files</Filter>\n    </ClCompile>\n'
    c = c.replace(block, '')

# Remove old header file references from filters
for old in ['Header\\Patty.h', 'Header\\Stove.h', 'Header\\Table.h', 'Header\\Ingredient.h']:
    block = '    <ClInclude Include="' + old + '">\n      <Filter>Header Files</Filter>\n    </ClInclude>\n'
    c = c.replace(block, '')

# Remove update_vcxproj.py reference
c = c.replace('    <None Include="update_vcxproj.py" />\n', '')

with open(p, 'w', encoding='utf-8') as f:
    f.write(c)

print('Filters updated successfully')

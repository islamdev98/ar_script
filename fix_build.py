# Run from repo root: python fix_build.py   (works with CRLF or LF, safe to run twice)
import re, io

def rd(p):
    b = open(p, 'rb').read().decode('utf-8')
    crlf = '\r\n' in b
    return b.replace('\r\n', '\n'), crlf

def wr(p, s, crlf):
    if crlf: s = s.replace('\n', '\r\n')
    open(p, 'wb').write(s.encode('utf-8'))

def add_inc(s, incs):
    for h in incs:
        line = '#include <%s>' % h
        if line in s: continue
        i = [m.end() for m in re.finditer(r'^#include .*$', s, re.M)][-1]
        s = s[:i] + '\n' + line + s[i:]
    return s

# 1) ar_script.cpp: ArScript is in the global namespace, remove the wrong wrapper
p = 'src/ar_script.cpp'; s, c = rd(p)
marker = "// Expose declared signals to Godot's editor/API reflection.\nnamespace godot {\n"
if marker in s:
    s = s.replace(marker, "// Expose declared signals to Godot's editor/API reflection.\n")
    k = s.rindex('} // namespace godot')
    s = s[:k] + s[k + len('} // namespace godot'):].lstrip('\n') if s[k+len('} // namespace godot'):].strip() == '' else s[:k] + s[k + len('} // namespace godot'):]
s = add_inc(s, ['cstdint'])
wr(p, s, c)

# 2) register_types.cpp: callp/CallError are not in godot-cpp, use has_method + callv
p = 'src/register_types.cpp'; s, c = rd(p)
a = s.find('        Callable::CallError call_error;')
if a != -1:
    b = s.index('        if (!variant_to_api_value(result, return_value)) {', a)
    s = s[:a] + '''        StringName method_name(String::utf8(method.c_str(), (int)method.size()));
        if (!owner->has_method(method_name)) {
            error = "Godot method not found: " + method;
            return false;
        }
        Array call_args;
        for (const Variant &value : values) call_args.push_back(value);
        Variant result = owner->callv(method_name, call_args);
''' + s[b:]
wr(p, s, c)

# 3) CMakeLists.txt: stop Visual Studio from adding bin/Release/
p = 'CMakeLists.txt'; s, c = rd(p)
for k in ('RUNTIME', 'LIBRARY', 'ARCHIVE'):
    s = s.replace('%s_OUTPUT_DIRECTORY "${AR_BIN_DIR}"' % k, '%s_OUTPUT_DIRECTORY "$<1:${AR_BIN_DIR}>"' % k)
wr(p, s, c)

# 4) explicit std headers (MSVC is stricter than gcc)
p = 'src/ar_api_vm.cpp'; s, c = rd(p); wr(p, add_inc(s, ['algorithm', 'utility']), c)
for p in ('src/ar_language.h', 'src/ar_resource_format.h', 'src/ar_runtime.h'):
    s, c = rd(p); wr(p, add_inc(s, ['cstdint']), c)
print('done')

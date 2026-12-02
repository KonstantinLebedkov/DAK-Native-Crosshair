"""Readable equivalent PSC for the structurally emitted exact-PC continuation."""
def render(function):
 locals=[(n,t) for n,t in function['locals'] if t.lower()!='none']
 names={n.lower():'DAKN_L'+str(i) for i,(n,t) in enumerate(locals)}
 types={n.lower():t for n,t in function['params']+function['locals']}
 def value(arg):
  tag,v=arg
  if tag==0:return 'None'
  if tag==1:
   if v.lower() in names:return names[v.lower()]
   if v.startswith('::') and v.lower().endswith('_var'):return v[2:-4]
   return v
  if tag==2:return '"'+v.replace('"','\\"')+'"'
  if tag==5:return 'True' if v else 'False'
  return str(v)
 args=['ObjectReference ref','Int DAKN_ResumePC']+[t+' '+names[n.lower()] for n,t in locals]
 lines=['; Readable state-machine equivalent of the optimized original-opcode resume.',
        '; The build grafts the original 70 operations behind an exact-PC dispatcher.',
        'Function DAKN_Resume('+', '.join(args)+')','    Int DAKN_PC = DAKN_ResumePC','    Int DAKN_Next',
        '    While DAKN_PC >= 0 && DAKN_PC < '+str(len(function['ops'])),
        '        DAKN_Next = DAKN_PC + 1']
 pcLines=[]
 for pc,(op,a) in enumerate(function['ops']):
  pcLines.append(len(lines)+1)
  lines.append('        '+('If' if pc==0 else 'ElseIf')+' DAKN_PC == '+str(pc))
  text=[]
  if op==0:pass
  elif op==13:text=[value(a[0])+' = '+value(a[1])]
  elif op==14:text=[value(a[0])+' = '+('None' if a[1][0]==0 else '('+value(a[1])+' As '+types[a[0][1].lower()]+')')]
  elif op==10:text=[value(a[0])+' = !'+value(a[1])]
  elif op in [15,18]:text=[value(a[0])+' = ('+value(a[1])+(' == ' if op==15 else ' > ')+value(a[2])+')']
  elif op==20:text=['DAKN_Next = '+str(pc+a[0][1])]
  elif op in [21,22]:text=['If '+('!' if op==22 else '')+'('+value(a[0])+' As Bool)','    DAKN_Next = '+str(pc+a[1][1]),'EndIf']
  elif op in [23,25]:
   base=value(a[1]) if op==23 else a[0][1];method=a[0][1] if op==23 else a[1][1]
   call=base+'.'+method+'('+', '.join(value(arg) for arg in a[3:])+')'
   text=[call if types[a[2][1].lower()].lower()=='none' else value(a[2])+' = '+call]
  elif op==28:text=[value(a[2])+' = '+value(a[1])+'.'+a[0][1]]
  elif op==26:text=['Return']
  else:raise AssertionError(op)
  lines.extend('            '+t for t in text)
 lines+=['        EndIf','        DAKN_PC = DAKN_Next','    EndWhile','EndFunction']
 return '\n'.join(lines)+'\n',pcLines

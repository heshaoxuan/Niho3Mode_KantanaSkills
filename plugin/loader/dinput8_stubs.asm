OPTION CASEMAP:NONE

EXTERN EnsureRealDinput8Loaded:PROC
EXTERN g_pfnDirectInput8Create:QWORD
EXTERN g_pfnDllCanUnloadNow:QWORD
EXTERN g_pfnDllGetClassObject:QWORD
EXTERN g_pfnDllRegisterServer:QWORD
EXTERN g_pfnDllUnregisterServer:QWORD
EXTERN g_pfnGetdfDIJoystick:QWORD

.code

PROXY_STUB MACRO stubName:REQ, targetPtr:REQ
    LOCAL done, fail_ret

    PUBLIC stubName
stubName PROC
    mov  rax, qword ptr [targetPtr]
    test rax, rax
    jnz  short done

    push rcx
    push rdx
    push r8
    push r9
    ; Four pushes leave RSP at 8 mod 16. Reserve 20h shadow space and 8 bytes of padding.
    sub  rsp, 28h
    call EnsureRealDinput8Loaded
    add  rsp, 28h
    pop  r9
    pop  r8
    pop  rdx
    pop  rcx

    mov  rax, qword ptr [targetPtr]
    test rax, rax
    jz   short fail_ret
done:
    jmp  rax

fail_ret:
    mov  eax, 80004005h  ; E_FAIL
    ret
stubName ENDP
ENDM

PROXY_STUB Proxy_DirectInput8Create, g_pfnDirectInput8Create
PROXY_STUB Proxy_DllCanUnloadNow, g_pfnDllCanUnloadNow
PROXY_STUB Proxy_DllGetClassObject, g_pfnDllGetClassObject
PROXY_STUB Proxy_DllRegisterServer, g_pfnDllRegisterServer
PROXY_STUB Proxy_DllUnregisterServer, g_pfnDllUnregisterServer
PROXY_STUB Proxy_GetdfDIJoystick, g_pfnGetdfDIJoystick

END

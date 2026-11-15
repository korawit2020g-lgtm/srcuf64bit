$ErrorActionPreference = 'Stop'
$rootPath = Split-Path -Parent $PSScriptRoot
if ([IO.Path]::GetFullPath($rootPath).TrimEnd('\') -ine 'F:\srcuf64bit') { throw 'Fixed F: reconstruction tree required.' }

$encoding = [System.Text.Encoding]::GetEncoding(28591)

function Update-LegacyFile([string]$path, [scriptblock]$transform) {
    if (-not [IO.Path]::GetFullPath($path).StartsWith($rootPath + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Reconstruction path escaped F: source tree.' }
    $text = $encoding.GetString([IO.File]::ReadAllBytes($path))
    $updated = & $transform $text
    if ($updated -eq $text) {
        throw "No changes made to $path"
    }
    [System.IO.File]::WriteAllBytes($path, $encoding.GetBytes($updated))
    Write-Host "Patched $path"
}

Update-LegacyFile (Join-Path $rootPath 'Lib_Engine\Utils\HPro.cpp') {
    param($text)
    if ([regex]::Matches($text, '__w64 unsigned long pBytesRead;').Count -ne 1) {
        throw 'Unexpected ReadProcessMemory byte-count declaration'
    }
    $text.Replace('__w64 unsigned long pBytesRead;', 'SIZE_T pBytesRead;')
}

Update-LegacyFile (Join-Path $rootPath 'Lib_Engine\Meshs\DxFrameMesh.cpp') {
    param($text)
    $replacements = @{
        '    DWORD cbSize;' = '    SIZE_T cbSize;'
        '    DWORD cchName;' = '    SIZE_T cchName;'
        "`tDWORD cchName;" = "`tSIZE_T cchName;"
        "`tDWORD dwSize;" = "`tSIZE_T dwSize;"
    }
    foreach ($old in $replacements.Keys) {
        if (-not $text.Contains($old)) { throw "Missing expected declaration: $old" }
        $text = $text.Replace($old, $replacements[$old])
    }
    $text
}

$effectFiles = @(
    'DxEffectWaterLight.cpp',
    'DxEffectSpecular2.cpp',
    'DxEffectSpecReflect.cpp',
    'DxEffectShadowLow.cpp',
    'DxEffectRainDrop.cpp',
    'DxEffectNeon.cpp',
    'DxEffectMultiTex.cpp',
    'DxEffectGrass.cpp',
    'DxEffectGlow.cpp',
    'DxEffectCloth.cpp'
)
foreach ($name in $effectFiles) {
    $path = Join-Path (Join-Path $rootPath 'Lib_Engine\DxEffect') $name
    Update-LegacyFile $path {
        param($text)
        $pattern = '(?m)^(\s*)SFile << (sizeof[^;]+);'
        if ([regex]::Matches($text, $pattern).Count -ne 1) {
            throw "Expected one serialized-size expression in $path"
        }
        [regex]::Replace($text, $pattern, '$1SFile << static_cast<DWORD>($2);', 1)
    }
}

Update-LegacyFile (Join-Path $rootPath 'Lib_Engine\Utils\ExceptionHandler.cpp') {
    param($text)

    $asmPattern = '(?s)\t\tDWORD\* pStackTop;\r?\n\r?\n\t\t__asm\r?\n\t\t\{.*?\t\t\}\r?\n'
    if ([regex]::Matches($text, $asmPattern).Count -ne 1) {
        throw 'Unexpected stack-top assembly block'
    }
    $stackTop = @'
		DWORD* pStackTop;

#ifdef _WIN64
		MEMORY_BASIC_INFORMATION StackInfo;
		if (VirtualQuery(pStack, &StackInfo, sizeof(StackInfo)) == 0)
			return;
		pStackTop = reinterpret_cast<DWORD*>(
			reinterpret_cast<BYTE*>(StackInfo.BaseAddress) + StackInfo.RegionSize);
#else
		__asm
		{
			// Load the top (highest address) of the stack from the
			// thread information block. It will be found there in
			// Win9x and Windows NT.
			mov	eax, fs:[4]
			mov pStackTop, eax
		}
#endif
'@
    $text = [regex]::Replace($text, $asmPattern, $stackTop + "`r`n", 1)

    $registerPattern = '(?s)\t// Print out the register values in an XP error window compatible format\.\r?\n.*?\t\t\t\tContext->EFlags, Context->Esp, Context->SegSs\);'
    if ([regex]::Matches($text, $registerPattern).Count -ne 1) {
        throw 'Unexpected register dump block'
    }
    $registerDump = @'
	// Print out the register values in an XP error window compatible format.
	hprintf(LogFile, _T("\r\n"));
	hprintf(LogFile, _T("Context:\r\n"));
#ifdef _WIN64
	hprintf(LogFile, _T("RDI: 0x%016I64x  RSI: 0x%016I64x  RAX: 0x%016I64x\r\n"),
				Context->Rdi, Context->Rsi, Context->Rax);
	hprintf(LogFile, _T("RBX: 0x%016I64x  RCX: 0x%016I64x  RDX: 0x%016I64x\r\n"),
				Context->Rbx, Context->Rcx, Context->Rdx);
	hprintf(LogFile, _T("RIP: 0x%016I64x  RBP: 0x%016I64x  SegCs: 0x%04x\r\n"),
				Context->Rip, Context->Rbp, Context->SegCs);
	hprintf(LogFile, _T("EFlags: 0x%08x  RSP: 0x%016I64x  SegSs: 0x%04x\r\n"),
				Context->EFlags, Context->Rsp, Context->SegSs);
#else
	hprintf(LogFile, _T("EDI:    0x%08x  ESI: 0x%08x  EAX:   0x%08x\r\n"),
				Context->Edi, Context->Esi, Context->Eax);
	hprintf(LogFile, _T("EBX:    0x%08x  ECX: 0x%08x  EDX:   0x%08x\r\n"),
				Context->Ebx, Context->Ecx, Context->Edx);
	hprintf(LogFile, _T("EIP:    0x%08x  EBP: 0x%08x  SegCs: 0x%08x\r\n"),
				Context->Eip, Context->Ebp, Context->SegCs);
	hprintf(LogFile, _T("EFlags: 0x%08x  ESP: 0x%08x  SegSs: 0x%08x\r\n"),
				Context->EFlags, Context->Esp, Context->SegSs);
#endif
'@
    $text = [regex]::Replace($text, $registerPattern, $registerDump, 1)

    $contextMarker = "`tPCONTEXT          Context   = pExceptPtrs->ContextRecord;"
    if (-not $text.Contains($contextMarker)) { throw 'Missing exception context marker' }
    $contextPointers = @'
	PCONTEXT          Context   = pExceptPtrs->ContextRecord;
#ifdef _WIN64
	const ULONG_PTR InstructionPointer = static_cast<ULONG_PTR>(Context->Rip);
	const ULONG_PTR StackPointer = static_cast<ULONG_PTR>(Context->Rsp);
#else
	const ULONG_PTR InstructionPointer = static_cast<ULONG_PTR>(Context->Eip);
	const ULONG_PTR StackPointer = static_cast<ULONG_PTR>(Context->Esp);
#endif
'@
    $text = $text.Replace($contextMarker, $contextPointers)
    $text = $text.Replace('(void*)Context->Eip', 'reinterpret_cast<void*>(InstructionPointer)')

    $locationPattern = '(?s)\thprintf\(hLogFile, _T\("%s caused %s \(0x%08x\) \\r\\nin module %s at %04x:%08x\.\\r\\n\\r\\n"\),\r?\n\s*szFileName, GetExceptionDescription\(Exception->ExceptionCode\),\r?\n\s*Exception->ExceptionCode,\r?\n\s*pszCrashModuleFileName, Context->SegCs, Context->Eip\);'
    if ([regex]::Matches($text, $locationPattern).Count -ne 1) {
        throw 'Unexpected exception-location output block'
    }
    $locationOutput = @'
#ifdef _WIN64
	hprintf(hLogFile, _T("%s caused %s (0x%08x) \r\nin module %s at %04x:%016I64x.\r\n\r\n"),
				szFileName, GetExceptionDescription(Exception->ExceptionCode),
				Exception->ExceptionCode,
				pszCrashModuleFileName, Context->SegCs, InstructionPointer);
#else
	hprintf(hLogFile, _T("%s caused %s (0x%08x) \r\nin module %s at %04x:%08x.\r\n\r\n"),
				szFileName, GetExceptionDescription(Exception->ExceptionCode),
				Exception->ExceptionCode,
				pszCrashModuleFileName, Context->SegCs, static_cast<DWORD>(InstructionPointer));
#endif
'@
    $text = [regex]::Replace($text, $locationPattern, $locationOutput, 1)

    $text = $text.Replace('BYTE * code = (BYTE *)Context->Eip;', 'BYTE * code = reinterpret_cast<BYTE*>(InstructionPointer);')
    $text = $text.Replace('DWORD* pStack = (DWORD *)Context->Esp;', 'DWORD* pStack = reinterpret_cast<DWORD*>(StackPointer);')
    $text
}

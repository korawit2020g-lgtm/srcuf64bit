$ErrorActionPreference = 'Stop'
$encoding = [System.Text.Encoding]::GetEncoding(28591)
$allowedBugTrapRoot = 'F:\srcuf64bit\BugTrap'
if ([IO.Path]::GetFullPath($PSCommandPath) -ine 'F:\srcuf64bit\Tools\FixBugTrapX64Pass1.ps1') {
    throw 'Run only the reviewed F rebuild copy of this compatibility script.'
}

function Assert-BugTrapPath([string]$path) {
    $full = [IO.Path]::GetFullPath($path)
    if (-not $full.StartsWith($allowedBugTrapRoot + '\', [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Compatibility write/read outside the fixed F BugTrap scope.'
    }
    $cursor = $full
    while ($cursor) {
        if ((Get-Item -LiteralPath $cursor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Reparse point prohibited.' }
        $cursor = [IO.Path]::GetDirectoryName($cursor.TrimEnd('\'))
    }
}

function Read-Legacy([string]$path) {
    Assert-BugTrapPath $path
    [System.IO.File]::ReadAllText($path, $encoding)
}

function Write-Legacy([string]$path, [string]$oldText, [string]$newText) {
    Assert-BugTrapPath $path
    if ($oldText -eq $newText) { throw "No changes made to $path" }
    if ([IO.File]::ReadAllText($path, $encoding) -cne $oldText) { throw 'File changed since compatibility preflight.' }
    [System.IO.File]::WriteAllText($path, $newText, $encoding)
    Write-Host "Patched $path"
}

$userDataFiles = @('AnimProgressBar.cpp','HexView.cpp','HyperLink.cpp','ImageView.cpp','Splitter.cpp','TextView.cpp')
foreach ($name in $userDataFiles) {
    $path = Join-Path 'F:\srcuf64bit\BugTrap' $name
    $text = Read-Legacy $path
    if (-not $text.Contains('GWL_USERDATA')) { throw "Missing GWL_USERDATA in $path" }
    Write-Legacy $path $text ($text.Replace('GWL_USERDATA', 'GWLP_USERDATA'))
}

$path = 'F:\srcuf64bit\BugTrap\BugTrap.cpp'
$text = Read-Legacy $path
$old = 'CLogLink* pLogLink = g_arrLogLinks[nLogFileIndexOrName];'
$new = 'CLogLink* pLogLink = g_arrLogLinks[static_cast<size_t>(nLogFileIndexOrName)];'
if ([regex]::Matches($text, [regex]::Escape($old)).Count -ne 1) { throw 'Unexpected log-link index expression' }
Write-Legacy $path $text ($text.Replace($old, $new))

$path = 'F:\srcuf64bit\BugTrap\BugTrapUI.cpp'
$text = Read-Legacy $path
if ([regex]::Matches($text, 'DWORD dwResult;').Count -lt 1) { throw 'Missing BugTrapUI timeout result' }
$updated = [regex]::Replace($text, 'DWORD dwResult;', 'DWORD_PTR dwResult;', 1)
Write-Legacy $path $text $updated

$path = 'F:\srcuf64bit\BugTrap\ResManager.cpp'
$text = Read-Legacy $path
$updated = $text.Replace('DWORD dwResult;', 'DWORD_PTR dwResult;')
$updated = $updated.Replace('GetClassLong(hwndParent, GCL_HICON)', 'GetClassLongPtr(hwndParent, GCLP_HICON)')
$updated = $updated.Replace('GetClassLong(hwndParent, GCL_HICONSM)', 'GetClassLongPtr(hwndParent, GCLP_HICONSM)')
if ($updated -eq $text) { throw 'Unexpected resource-manager pointer APIs' }
Write-Legacy $path $text $updated

$path = 'F:\srcuf64bit\BugTrap\WaitDlg.cpp'
$text = Read-Legacy $path
$old = 'SetWindowLong(hwnd, DWL_MSGRESULT, HTCAPTION);'
$new = 'SetWindowLongPtr(hwnd, DWLP_MSGRESULT, HTCAPTION);'
if (-not $text.Contains($old)) { throw 'Unexpected dialog result API' }
Write-Legacy $path $text ($text.Replace($old, $new))

$path = 'F:\srcuf64bit\BugTrap\SymEngine.h'
$text = Read-Legacy $path
$oldCallback = 'return ReadProcessMemory(GetCurrentProcess(), (PVOID)pBaseAddress, pBuffer, nSize, pNumberOfBytesRead);'
$newCallback = @'
	SIZE_T nBytesRead = 0;
	BOOL bResult = ReadProcessMemory(GetCurrentProcess(), (PVOID)pBaseAddress, pBuffer, nSize, &nBytesRead);
	if (pNumberOfBytesRead != NULL)
		*pNumberOfBytesRead = static_cast<DWORD>(nBytesRead);
	return bResult;
'@
if (-not $text.Contains($oldCallback)) { throw 'Unexpected ReadProcessMemory callback' }
$updated = $text.Replace($oldCallback, $newCallback.TrimEnd("`r","`n"))
$updated = [regex]::Replace($updated, '(m_sz(?:Eax|Ebx|Ecx|Edx|Esi|Edi|Esp|Ebp|Eip)\[)16(\])', '${1}24$2')
Write-Legacy $path $text $updated

$path = 'F:\srcuf64bit\BugTrap\SymEngine.cpp'
$text = Read-Legacy $path
$updated = $text

$includeMarker = '#include "StdAfx.h"'
if (-not $updated.Contains($includeMarker)) { throw 'Missing SymEngine include marker' }
$machineMacro = @'
#include "StdAfx.h"

#ifdef _WIN64
#define BUGTRAP_IMAGE_FILE_MACHINE IMAGE_FILE_MACHINE_AMD64
#else
#define BUGTRAP_IMAGE_FILE_MACHINE IMAGE_FILE_MACHINE_I386
#endif
'@
$updated = $updated.Replace($includeMarker, $machineMacro)
$updated = $updated.Replace('FStackWalk64(IMAGE_FILE_MACHINE_I386,', 'FStackWalk64(BUGTRAP_IMAGE_FILE_MACHINE,')

$valuesPattern = '(?s)#define CONVERT_REGISTER_VALUE_TO_STRING\(reg, digits\).*?#undef CONVERT_REGISTER_VALUE_TO_STRING'
if ([regex]::Matches($updated, $valuesPattern).Count -ne 1) { throw 'Unexpected register value conversion block' }
$valuesBlock = @'
#ifdef _WIN64
#define CONVERT_REGISTER64_VALUE_TO_STRING(dst, reg) \
	_stprintf(rRegVals.m_sz##dst, _T("0x%016I64X"), static_cast<unsigned __int64>(m_pExceptionPointers->ContextRecord->reg));
	CONVERT_REGISTER64_VALUE_TO_STRING(Eax, Rax);
	CONVERT_REGISTER64_VALUE_TO_STRING(Ebx, Rbx);
	CONVERT_REGISTER64_VALUE_TO_STRING(Ecx, Rcx);
	CONVERT_REGISTER64_VALUE_TO_STRING(Edx, Rdx);
	CONVERT_REGISTER64_VALUE_TO_STRING(Esi, Rsi);
	CONVERT_REGISTER64_VALUE_TO_STRING(Edi, Rdi);
	CONVERT_REGISTER64_VALUE_TO_STRING(Esp, Rsp);
	CONVERT_REGISTER64_VALUE_TO_STRING(Ebp, Rbp);
	CONVERT_REGISTER64_VALUE_TO_STRING(Eip, Rip);
#undef CONVERT_REGISTER64_VALUE_TO_STRING
#define CONVERT_REGISTER_VALUE_TO_STRING(reg, digits) \
	_stprintf(rRegVals.m_sz##reg, _T("0x%0") _T(#digits) _T("lX"), m_pExceptionPointers->ContextRecord->reg);
	CONVERT_REGISTER_VALUE_TO_STRING(SegCs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegDs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegSs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegEs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegFs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegGs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(EFlags, 8);
#undef CONVERT_REGISTER_VALUE_TO_STRING
#else
#define CONVERT_REGISTER_VALUE_TO_STRING(reg, digits) \
	_stprintf(rRegVals.m_sz##reg, _T("0x%0") _T(#digits) _T("lX"), m_pExceptionPointers->ContextRecord->reg);
	CONVERT_REGISTER_VALUE_TO_STRING(Eax, 8);
	CONVERT_REGISTER_VALUE_TO_STRING(Ebx, 8);
	CONVERT_REGISTER_VALUE_TO_STRING(Ecx, 8);
	CONVERT_REGISTER_VALUE_TO_STRING(Edx, 8);
	CONVERT_REGISTER_VALUE_TO_STRING(Esi, 8);
	CONVERT_REGISTER_VALUE_TO_STRING(Edi, 8);
	CONVERT_REGISTER_VALUE_TO_STRING(Esp, 8);
	CONVERT_REGISTER_VALUE_TO_STRING(Ebp, 8);
	CONVERT_REGISTER_VALUE_TO_STRING(Eip, 8);
	CONVERT_REGISTER_VALUE_TO_STRING(SegCs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegDs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegSs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegEs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegFs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(SegGs, 4);
	CONVERT_REGISTER_VALUE_TO_STRING(EFlags, 8);
#undef CONVERT_REGISTER_VALUE_TO_STRING
#endif
'@
$updated = [regex]::Replace($updated, $valuesPattern, $valuesBlock, 1)

$stringPattern = '(?s)\t_stprintf\(pszRegString,\s*\r?\n\s*_T\("EAX=.*?ContextRecord->SegGs\);'
if ([regex]::Matches($updated, $stringPattern).Count -ne 1) { throw 'Unexpected register string block' }
$stringBlock = @'
#ifdef _WIN64
	_stprintf(pszRegString,
	           _T("RAX=%016I64X  RBX=%016I64X  RCX=%016I64X  RDX=%016I64X\r\n")
	           _T("RSI=%016I64X  RDI=%016I64X  FLG=%08X\r\n")
	           _T("RBP=%016I64X  RSP=%016I64X  RIP=%016I64X\r\n")
	           _T("CS=%04X  DS=%04X  SS=%04X  ES=%04X  FS=%04X  GS=%04X"),
	           m_pExceptionPointers->ContextRecord->Rax,
	           m_pExceptionPointers->ContextRecord->Rbx,
	           m_pExceptionPointers->ContextRecord->Rcx,
	           m_pExceptionPointers->ContextRecord->Rdx,
	           m_pExceptionPointers->ContextRecord->Rsi,
	           m_pExceptionPointers->ContextRecord->Rdi,
	           m_pExceptionPointers->ContextRecord->EFlags,
	           m_pExceptionPointers->ContextRecord->Rbp,
	           m_pExceptionPointers->ContextRecord->Rsp,
	           m_pExceptionPointers->ContextRecord->Rip,
	           m_pExceptionPointers->ContextRecord->SegCs,
	           m_pExceptionPointers->ContextRecord->SegDs,
	           m_pExceptionPointers->ContextRecord->SegSs,
	           m_pExceptionPointers->ContextRecord->SegEs,
	           m_pExceptionPointers->ContextRecord->SegFs,
	           m_pExceptionPointers->ContextRecord->SegGs);
#else
	_stprintf(pszRegString, 
	           _T("EAX=%08X  EBX=%08X  ECX=%08X  EDX=%08X\r\n")
	           _T("ESI=%08X  EDI=%08X  FLG=%08X\r\n")
	           _T("EBP=%08X  ESP=%08X  EIP=%08X\r\n")
	           _T("CS=%04X  DS=%04X  SS=%04X  ES=%04X  FS=%04X  GS=%04X"),
	           m_pExceptionPointers->ContextRecord->Eax,
	           m_pExceptionPointers->ContextRecord->Ebx,
	           m_pExceptionPointers->ContextRecord->Ecx,
	           m_pExceptionPointers->ContextRecord->Edx,
	           m_pExceptionPointers->ContextRecord->Esi,
	           m_pExceptionPointers->ContextRecord->Edi,
	           m_pExceptionPointers->ContextRecord->EFlags,
	           m_pExceptionPointers->ContextRecord->Ebp,
	           m_pExceptionPointers->ContextRecord->Esp,
	           m_pExceptionPointers->ContextRecord->Eip,
	           m_pExceptionPointers->ContextRecord->SegCs,
	           m_pExceptionPointers->ContextRecord->SegDs,
	           m_pExceptionPointers->ContextRecord->SegSs,
	           m_pExceptionPointers->ContextRecord->SegEs,
	           m_pExceptionPointers->ContextRecord->SegFs,
	           m_pExceptionPointers->ContextRecord->SegGs);
#endif
'@
$updated = [regex]::Replace($updated, $stringPattern, $stringBlock, 1)

$asmPattern = '(?s)\t\t__asm\r?\n\t\t\{.*?\r?\n\t\t\}\r?\n\t\}'
if ([regex]::Matches($updated, $asmPattern).Count -ne 1) { throw 'Unexpected context-capture assembly block' }
$asmReplacement = @'
#ifdef _WIN64
		ZeroMemory(&m_StartExceptionContext, sizeof(m_StartExceptionContext));
		RtlCaptureContext(&m_StartExceptionContext);
#else
		__asm
		{
			push eax
			push edi

			push es
			push ecx

			// EDI = &m_StartExceptionContext
			mov edi, [this]
			add edi, [m_StartExceptionContext]
			// ES = DS
			push ds
			pop es
			// ECX = sizeof(m_StartExceptionContext)
			mov ecx, size m_StartExceptionContext
			// EAX = 0
			xor eax, eax
			// store EDI
			push edi
			// ZeroMemory(&m_StartExceptionContext, sizeof(m_StartExceptionContext))
			cld
			rep stosb
			// restore EDI
			pop edi

			pop ecx
			pop es

			// fill m_StartExceptionContext
			mov dword ptr [edi] CONTEXT.ContextFlags, CONTEXT_FULL
			mov dword ptr [edi] CONTEXT.Eax, eax
			mov dword ptr [edi] CONTEXT.Ecx, ecx
			mov dword ptr [edi] CONTEXT.Edx, edx
			mov dword ptr [edi] CONTEXT.Ebx, ebx
			mov dword ptr [edi] CONTEXT.Esi, esi
			mov dword ptr [edi] CONTEXT.Edi, edi
			mov word ptr [edi] CONTEXT.SegSs, ss
			mov word ptr [edi] CONTEXT.SegCs, cs
			mov word ptr [edi] CONTEXT.SegDs, ds
			mov word ptr [edi] CONTEXT.SegEs, es
			mov word ptr [edi] CONTEXT.SegFs, fs
			mov word ptr [edi] CONTEXT.SegGs, gs
			pushfd
			pop [edi] CONTEXT.EFlags
			mov eax, [ebp]
			mov dword ptr [edi] CONTEXT.Ebp, eax
			mov eax, [ebp + 4]
			mov dword ptr [edi] CONTEXT.Eip, eax
			lea eax, [ebp + 8]
			mov dword ptr [edi] CONTEXT.Esp, eax

			pop edi
			pop eax
		}
#endif
	}
'@
$updated = [regex]::Replace($updated, $asmPattern, $asmReplacement, 1)

$frame1 = @'
	pStackFrame->AddrPC.Mode = AddrModeFlat;
	pStackFrame->AddrPC.Offset = m_StartExceptionContext.Eip;
	pStackFrame->AddrPC.Segment = (WORD)m_StartExceptionContext.SegCs;
	pStackFrame->AddrStack.Mode = AddrModeFlat;
	pStackFrame->AddrStack.Offset = m_StartExceptionContext.Esp;
	pStackFrame->AddrStack.Segment = (WORD)m_StartExceptionContext.SegSs;
	pStackFrame->AddrFrame.Mode = AddrModeFlat;
	pStackFrame->AddrFrame.Offset = m_StartExceptionContext.Ebp;
	pStackFrame->AddrFrame.Segment = (WORD)m_StartExceptionContext.SegEs;
'@
$frame1 = $frame1.Replace("`r`n", "`n").Replace("`n", "`r`n")
if (-not $updated.Contains($frame1)) { throw 'Unexpected first stack-frame initialization' }
$frame1New = @'
	pStackFrame->AddrPC.Mode = AddrModeFlat;
#ifdef _WIN64
	pStackFrame->AddrPC.Offset = m_StartExceptionContext.Rip;
	pStackFrame->AddrStack.Offset = m_StartExceptionContext.Rsp;
	pStackFrame->AddrFrame.Offset = m_StartExceptionContext.Rbp;
#else
	pStackFrame->AddrPC.Offset = m_StartExceptionContext.Eip;
	pStackFrame->AddrStack.Offset = m_StartExceptionContext.Esp;
	pStackFrame->AddrFrame.Offset = m_StartExceptionContext.Ebp;
#endif
	pStackFrame->AddrPC.Segment = (WORD)m_StartExceptionContext.SegCs;
	pStackFrame->AddrStack.Mode = AddrModeFlat;
	pStackFrame->AddrStack.Segment = (WORD)m_StartExceptionContext.SegSs;
	pStackFrame->AddrFrame.Mode = AddrModeFlat;
	pStackFrame->AddrFrame.Segment = (WORD)m_StartExceptionContext.SegEs;
'@
$updated = $updated.Replace($frame1, $frame1New)

$frame2 = @'
	m_swContext.m_stFrame.AddrPC.Mode = AddrModeFlat;
	m_swContext.m_stFrame.AddrPC.Offset = m_swContext.m_context.Eip;
	m_swContext.m_stFrame.AddrStack.Mode = AddrModeFlat;
	m_swContext.m_stFrame.AddrStack.Offset = m_swContext.m_context.Esp;
	m_swContext.m_stFrame.AddrFrame.Mode = AddrModeFlat;
	m_swContext.m_stFrame.AddrFrame.Offset = m_swContext.m_context.Ebp;
'@
$frame2 = $frame2.Replace("`r`n", "`n").Replace("`n", "`r`n")
if (-not $updated.Contains($frame2)) { throw 'Unexpected second stack-frame initialization' }
$frame2New = @'
	m_swContext.m_stFrame.AddrPC.Mode = AddrModeFlat;
	m_swContext.m_stFrame.AddrStack.Mode = AddrModeFlat;
	m_swContext.m_stFrame.AddrFrame.Mode = AddrModeFlat;
#ifdef _WIN64
	m_swContext.m_stFrame.AddrPC.Offset = m_swContext.m_context.Rip;
	m_swContext.m_stFrame.AddrStack.Offset = m_swContext.m_context.Rsp;
	m_swContext.m_stFrame.AddrFrame.Offset = m_swContext.m_context.Rbp;
#else
	m_swContext.m_stFrame.AddrPC.Offset = m_swContext.m_context.Eip;
	m_swContext.m_stFrame.AddrStack.Offset = m_swContext.m_context.Esp;
	m_swContext.m_stFrame.AddrFrame.Offset = m_swContext.m_context.Ebp;
#endif
'@
$updated = $updated.Replace($frame2, $frame2New)

$segmentOld = @'
	WORD wExceptionSegment; // wExceptionSegment = m_swContext.m_stFrame.AddrPC.Segment;
	__asm { mov word ptr [wExceptionSegment], cs }
	_stprintf(rEntry.m_szAddress, 
	            _T("%04lX:%08lX"), wExceptionSegment, dwExceptionAddress);
'@
$segmentOld = $segmentOld.Replace("`r`n", "`n").Replace("`n", "`r`n")
if (-not $updated.Contains($segmentOld)) { throw 'Unexpected exception-address formatter' }
$segmentNew = @'
	WORD wExceptionSegment = m_swContext.m_context.SegCs;
#ifdef _WIN64
	_stprintf(rEntry.m_szAddress,
	            _T("%04X:%016I64X"), wExceptionSegment, dwExceptionAddress);
#else
	_stprintf(rEntry.m_szAddress,
	            _T("%04X:%08I64X"), wExceptionSegment, dwExceptionAddress);
#endif
'@
$updated = $updated.Replace($segmentOld, $segmentNew)

Write-Legacy $path $text $updated

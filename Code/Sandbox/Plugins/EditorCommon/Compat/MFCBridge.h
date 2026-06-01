// MFC-to-Compat Bridge — for MFC consumer modules linking against non-MFC EditorCommon
// Include this header AFTER Variable.h. Use IVarGetCString() instead of pVar->Get().
#pragma once

// Raw pointer overload (works for IVariable*, CVariable<T>*, etc.)
template<typename TVar, typename TStr>
inline void IVarGetCString(TVar* pVar, TStr& out) { string s; pVar->Get(s); out = s.GetString(); }
template<typename TVar>
inline void IVarGetCString(TVar* pVar, string& out) { pVar->Get(out); }

// _smart_ptr overload - requires IVariable to be declared (include this AFTER Variable.h)
inline void IVarGetCString(const _smart_ptr<IVariable>& pVar, CString& out) { string s; pVar->Get(s); out = s.GetString(); }

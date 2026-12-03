#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SMergeSortItem
{
    uint key;
    uint payload;
};

struct type_RWStructuredBuffer_SMergeSortItem
{
    SMergeSortItem _m0[1];
};

struct type_MergeSortParams
{
    int c_inputBlockSize;
};

constant uint _28 = {};

kernel void MergeSortCS(device type_RWStructuredBuffer_SMergeSortItem& MergeSortInput [[buffer(0)]], device type_RWStructuredBuffer_SMergeSortItem& MergeSortOutput [[buffer(1)]], constant type_MergeSortParams& MergeSortParams [[buffer(2)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _33 = MergeSortParams.c_inputBlockSize << 1;
    uint _35 = uint(_33);
    int _38 = _33 * int(gl_GlobalInvocationID.x / _35);
    int _39 = _38 + MergeSortParams.c_inputBlockSize;
    int _41 = int(gl_GlobalInvocationID.x % _35);
    int _42 = min(_41, MergeSortParams.c_inputBlockSize);
    int _44 = max(0, (_41 - MergeSortParams.c_inputBlockSize));
    int _60;
    bool _62;
    int _47;
    int _50;
    uint _52;
    uint _54;
    uint _56;
    uint _58;
    int _46 = _42;
    int _49 = _44;
    uint _51;
    uint _53;
    uint _55;
    uint _57;
    int _59 = _42;
    bool _61 = false;
    for (; !_61; _46 = _47, _49 = _50, _51 = _52, _53 = _54, _55 = _56, _57 = _58, _59 = _60, _61 = _62)
    {
        int _66 = _41 - _59;
        uint _76;
        if (_59 < MergeSortParams.c_inputBlockSize)
        {
            uint _71 = uint(_38 + _59);
            _76 = MergeSortInput._m0[_71].key;
            _52 = MergeSortInput._m0[_71].payload;
        }
        else
        {
            _76 = 4294967295u;
            _52 = _51;
        }
        uint _86;
        if (_66 < MergeSortParams.c_inputBlockSize)
        {
            uint _81 = uint(_39 + _66);
            _86 = MergeSortInput._m0[_81].key;
            _56 = MergeSortInput._m0[_81].payload;
        }
        else
        {
            _86 = 4294967295u;
            _56 = _55;
        }
        uint _97;
        if (_59 > 0)
        {
            uint _92 = uint((_38 + _59) - 1);
            _97 = MergeSortInput._m0[_92].key;
            _58 = MergeSortInput._m0[_92].payload;
        }
        else
        {
            _97 = 0u;
            _58 = _57;
        }
        uint _108;
        if (_66 > 0)
        {
            uint _103 = uint((_39 + _66) - 1);
            _108 = MergeSortInput._m0[_103].key;
            _54 = MergeSortInput._m0[_103].payload;
        }
        else
        {
            _108 = 0u;
            _54 = _53;
        }
        bool _111;
        bool _121;
        do
        {
            _111 = _97 < _86;
            if (_111)
            {
                _121 = true;
                break;
            }
            if (_97 > _86)
            {
                _121 = false;
                break;
            }
            if (_97 == _86)
            {
                _121 = _58 <= _56;
                break;
            }
            _121 = false;
            break;
        } while(false);
        bool _124;
        bool _134;
        do
        {
            _124 = _108 < _76;
            if (_124)
            {
                _134 = true;
                break;
            }
            if (_108 > _76)
            {
                _134 = false;
                break;
            }
            if (_108 == _76)
            {
                _134 = _54 <= _52;
                break;
            }
            _134 = false;
            break;
        } while(false);
        bool _135 = _121 && _134;
        if (_135)
        {
            bool _150;
            do
            {
                if (_76 < _86)
                {
                    _150 = true;
                    break;
                }
                if (_76 > _86)
                {
                    _150 = false;
                    break;
                }
                if (_76 == _86)
                {
                    _150 = _52 <= _56;
                    break;
                }
                _150 = false;
                break;
            } while(false);
            if (_150)
            {
                MergeSortOutput._m0[uint(_38 + _41)] = MergeSortInput._m0[uint(_38 + _59)];
            }
            else
            {
                MergeSortOutput._m0[uint(_38 + _41)] = MergeSortInput._m0[uint(_39 + _66)];
            }
        }
        _62 = _135 ? true : _61;
        bool _179;
        do
        {
            if (_111)
            {
                _179 = true;
                break;
            }
            if (_97 > _86)
            {
                _179 = false;
                break;
            }
            if (_97 == _86)
            {
                _179 = _58 <= _56;
                break;
            }
            _179 = false;
            break;
        } while(false);
        if (!_179)
        {
            _47 = _59 - 1;
        }
        else
        {
            _47 = _46;
        }
        bool _195;
        do
        {
            if (_124)
            {
                _195 = true;
                break;
            }
            if (_108 > _76)
            {
                _195 = false;
                break;
            }
            if (_108 == _76)
            {
                _195 = _54 <= _52;
                break;
            }
            _195 = false;
            break;
        } while(false);
        if (!_195)
        {
            _50 = _59 + 1;
        }
        else
        {
            _50 = _49;
        }
        _60 = (_50 + _47) >> 1;
    }
}


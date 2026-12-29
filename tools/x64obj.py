"""Visual C++ writes 8-byte relocations (ADDR64) for the initial values of 4-byte pointers (__ptr32) too. All our addresses are below 2 GB, so
4 bytes (ADDR32) do for both: the upper half of an 8-byte pointer is zero already."""
import struct


def fix(obj):
    obj = bytearray(obj)
    machine, sections = struct.unpack_from('<HH', obj)
    assert machine == 0x8664, 'not a plain x64 object'
    for i in range(sections):
        header = 20 + 40 * i
        table, _, count = struct.unpack_from('<IIH', obj, header + 24)
        assert not struct.unpack_from('<I', obj, header + 36)[0] & 0x1000000, 'more than 65535 relocations'
        for entry in range(table, table + 10 * count, 10):
            if struct.unpack_from('<H', obj, entry + 8)[0] == 1:
                struct.pack_into('<H', obj, entry + 8, 2)
    return bytes(obj)

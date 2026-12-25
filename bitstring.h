/*
 * Copyright (c) 1989 The Regents of the University of California.
 * All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Paul Vixie.
 *
 * Redistribution and use in source and binary forms are permitted
 * provided that the above copyright notice and this paragraph are
 * duplicated in all such forms and that any documentation,
 * advertising materials, and other materials related to such
 * distribution and use acknowledge that the software was developed
 * by the University of California, Berkeley.  The name of the
 * University may not be used to endorse or promote products derived
 * from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 *
 *	@(#)bitstring.h	5.2 (Berkeley) 4/4/90
 */

typedef unsigned char bitstr_t;

/* internal macros */
                                /* byte of the bitstring bit is in */
/* in other words, _bit_byte(bitnum) is the index (starting from 0) of the byte
 * which contain the bit number 'bitnum' */
#define	_bit_byte(bit) \
	((bit) >> 3)

                                /* mask for the bit within its byte */
#define	_bit_mask(bit) \
	(1 << ((bit)&0x7))

/* external macros */
/* Compute the number of bitstr_t bytes needed to hold nbits bits.
 * Arguments: nbits - non-negative bit count (<= 0 yields 0).
 * Invariants / Postconditions: returns ceil(nbits / 8) for nbits > 0, 0 for nbits <= 0.
 * Return value: number of bytes (integer expression). */
#define	bitstr_size(nbits) \
	((((nbits) - 1) >> 3) + 1)

/* Dynamically allocate a zero-initialized bitstring holding nbits bits.
 * Arguments: nbits - non-negative number of bits to allocate.
 * Postconditions / Invariants: allocates bitstr_size(nbits) * sizeof(bitstr_t)
 *   zero-initialized bytes; caller owns the memory and must free() it.
 * Return value: pointer to the allocated bitstring, or NULL on allocation failure. */
#define	bit_alloc(nbits) \
	(bitstr_t *)malloc(1, \
	    (unsigned int)bitstr_size(nbits) * sizeof(bitstr_t))

/* Declare a stack/struct bitstring array of name holding nbits bits.
 * Arguments: name - identifier; nbits - positive constant bit count.
 * Invariants: expands to (name)[bitstr_size(nbits)]. */
#define	bit_decl(name, nbits) \
	(name)[bitstr_size(nbits)]

/* Test whether bit N of bitstring name is set.
 * Arguments: name - non-NULL bitstring; bit - 0-based bit index in [0, nbits - 1].
 * Preconditions: name != NULL and 0 <= bit < nbits.
 * Return value: non-zero if bit is set, 0 if bit is clear. */
#define	bit_test(name, bit) \
	((name)[_bit_byte(bit)] & _bit_mask(bit))

/* Set bit N of bitstring name to 1.
 * Arguments: name - non-NULL bitstring; bit - 0-based bit index in [0, nbits - 1].
 * Preconditions: name != NULL and 0 <= bit < nbits.
 * Postconditions: bit_test(name, bit) is non-zero; all other bits are unchanged. */
#define	bit_set(name, bit) \
	(name)[_bit_byte(bit)] |= _bit_mask(bit)

/* Clear bit N of bitstring name to 0.
 * Arguments: name - non-NULL bitstring; bit - 0-based bit index in [0, nbits - 1].
 * Preconditions: name != NULL and 0 <= bit < nbits.
 * Postconditions: bit_test(name, bit) is 0; all other bits are unchanged. */
#define	bit_clear(name, bit) \
	(name)[_bit_byte(bit)] &= ~_bit_mask(bit)

/* Clear all bits in the inclusive range [start, stop] of bitstring name.
 * Arguments: name - non-NULL bitstring; start, stop - 0-based bit indices.
 * Preconditions: name != NULL and 0 <= start <= stop < nbits.
 * Postconditions: every bit in [start, stop] is 0; bits outside [start, stop] are unchanged. */
#define	bit_nclear(name, start, stop) { \
	register bitstr_t *_name = name; \
	register int _start = start, _stop = stop; \
	register int _startbyte = _bit_byte(_start); \
	register int _stopbyte = _bit_byte(_stop); \
	if (_startbyte == _stopbyte) { \
		_name[_startbyte] &= ((0xff >> (8 - (_start&0x7))) | \
				      (0xff << ((_stop&0x7) + 1))); \
	} else { \
		_name[_startbyte] &= 0xff >> (8 - (_start&0x7)); \
		while (++_startbyte < _stopbyte) \
			_name[_startbyte] = 0; \
		_name[_stopbyte] &= 0xff << ((_stop&0x7) + 1); \
	} \
}

/* Set all bits in the inclusive range [start, stop] of bitstring name.
 * Arguments: name - non-NULL bitstring; start, stop - 0-based bit indices.
 * Preconditions: name != NULL and 0 <= start <= stop < nbits.
 * Postconditions: every bit in [start, stop] is 1; bits outside [start, stop] are unchanged. */
#define	bit_nset(name, start, stop) { \
	register bitstr_t *_name = name; \
	register int _start = start, _stop = stop; \
	register int _startbyte = _bit_byte(_start); \
	register int _stopbyte = _bit_byte(_stop); \
	if (_startbyte == _stopbyte) { \
		_name[_startbyte] |= ((0xff << (_start&0x7)) & \
				    (0xff >> (7 - (_stop&0x7)))); \
	} else { \
		_name[_startbyte] |= 0xff << ((_start)&0x7); \
		while (++_startbyte < _stopbyte) \
	    		_name[_startbyte] = 0xff; \
		_name[_stopbyte] |= 0xff >> (7 - (_stop&0x7)); \
	} \
}

/* Find the index of the first clear (0) bit in [0, nbits - 1] of name.
 * Arguments: name - non-NULL bitstring; nbits - bit length; value - non-NULL int output pointer.
 * Preconditions: name != NULL, value != NULL, nbits >= 0.
 * Postconditions / Invariants: never reads past byte _bit_byte(nbits - 1);
 *   sets *value to the lowest index i in [0, nbits - 1] with bit i == 0, or -1 if none. */
#define	bit_ffc(name, nbits, value) { \
	register bitstr_t *_name = name; \
	register int _byte, _nbits = nbits; \
	register int _stopbyte = _bit_byte(_nbits), _value = -1; \
	for (_byte = 0; _byte <= _stopbyte; ++_byte) \
		if (_name[_byte] != 0xff) { \
			_value = _byte << 3; \
			for (_stopbyte = _name[_byte]; (_stopbyte&0x1); \
			    ++_value, _stopbyte >>= 1); \
			break; \
		} \
	*(value) = _value; \
}

/* Find the index of the first set (1) bit in [0, nbits - 1] of name.
 * Arguments: name - non-NULL bitstring; nbits - bit length; value - non-NULL int output pointer.
 * Preconditions: name != NULL, value != NULL, nbits >= 0.
 * Postconditions / Invariants: never reads past byte _bit_byte(nbits - 1);
 *   sets *value to the lowest index i in [0, nbits - 1] with bit i == 1, or -1 if none. */
#define	bit_ffs(name, nbits, value) { \
	register bitstr_t *_name = name; \
	register int _byte, _nbits = nbits; \
	register int _stopbyte = _bit_byte(_nbits), _value = -1; \
	for (_byte = 0; _byte <= _stopbyte; ++_byte) \
		if (_name[_byte]) { \
			_value = _byte << 3; \
			for (_stopbyte = _name[_byte]; !(_stopbyte&0x1); \
			    ++_value, _stopbyte >>= 1); \
			break; \
		} \
	*(value) = _value; \
}

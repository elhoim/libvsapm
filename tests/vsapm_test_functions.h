/*
 * Functions for testing
 *
 * Copyright (C) 2009-2026, Joachim Metz <joachim.metz@gmail.com>
 *
 * Refer to AUTHORS for acknowledgements.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#if !defined( _VSAPM_TEST_FUNCTIONS_H )
#define _VSAPM_TEST_FUNCTIONS_H

#include <common.h>
#include <types.h>

#include "vsapm_test_libbfio.h"
#include "vsapm_test_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* Custom IO handle to test error cases of the file IO handle functions
 */
typedef struct vsapm_test_custom_io_handle vsapm_test_custom_io_handle_t;

struct vsapm_test_custom_io_handle
{
	/* The data
	 */
	const uint8_t *data;

	/* The data size
	 */
	size_t data_size;

	/* The current offset
	 */
	off64_t offset;

	/* Value to indicate the IO handle is open
	 */
	int is_open;

	/* Value to indicate the is open function should fail
	 */
	int fail_is_open;

	/* Value to indicate the close function should fail
	 */
	int fail_close;

	/* Value to indicate the free function should fail
	 */
	int fail_free;
};

int vsapm_test_get_narrow_source(
     const system_character_t *source,
     char *narrow_string,
     size_t narrow_string_size,
     libcerror_error_t **error );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

int vsapm_test_get_wide_source(
     const system_character_t *source,
     wchar_t *wide_string,
     size_t wide_string_size,
     libcerror_error_t **error );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

int vsapm_test_open_file_io_handle(
     libbfio_handle_t **file_io_handle,
     uint8_t *data,
     size_t data_size,
     libcerror_error_t **error );

int vsapm_test_close_file_io_handle(
     libbfio_handle_t **file_io_handle,
     libcerror_error_t **error );

int vsapm_test_custom_io_handle_free(
     vsapm_test_custom_io_handle_t **io_handle,
     libcerror_error_t **error );

int vsapm_test_custom_io_handle_open(
     vsapm_test_custom_io_handle_t *io_handle,
     int access_flags,
     libcerror_error_t **error );

int vsapm_test_custom_io_handle_close(
     vsapm_test_custom_io_handle_t *io_handle,
     libcerror_error_t **error );

ssize_t vsapm_test_custom_io_handle_read(
         vsapm_test_custom_io_handle_t *io_handle,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error );

off64_t vsapm_test_custom_io_handle_seek_offset(
         vsapm_test_custom_io_handle_t *io_handle,
         off64_t offset,
         int whence,
         libcerror_error_t **error );

int vsapm_test_custom_io_handle_is_open(
     vsapm_test_custom_io_handle_t *io_handle,
     libcerror_error_t **error );

int vsapm_test_custom_io_handle_get_size(
     vsapm_test_custom_io_handle_t *io_handle,
     size64_t *size,
     libcerror_error_t **error );

int vsapm_test_initialize_custom_file_io_handle(
     libbfio_handle_t **file_io_handle,
     vsapm_test_custom_io_handle_t *io_handle,
     libcerror_error_t **error );

int vsapm_test_initialize_apm_volume_data(
     uint8_t *data,
     size_t data_size,
     uint32_t bytes_per_sector,
     libcerror_error_t **error );

int vsapm_test_write_apm_volume_file(
     const char *filename,
     size_t data_size,
     uint32_t bytes_per_sector,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _VSAPM_TEST_FUNCTIONS_H ) */


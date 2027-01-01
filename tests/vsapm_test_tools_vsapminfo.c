/*
 * Tools vsapminfo functions test program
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

#include <common.h>
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>

#if defined( HAVE_IO_H ) || defined( WINAPI )
#include <io.h>
#endif

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#include "vsapm_test_function_hooks.h"
#include "vsapm_test_functions.h"
#include "vsapm_test_libcerror.h"
#include "vsapm_test_libcnotify.h"
#include "vsapm_test_libvsapm.h"
#include "vsapm_test_macros.h"
#include "vsapm_test_memory.h"
#include "vsapm_test_rwlock.h"
#include "vsapm_test_unused.h"

#include "../vsapmtools/info_handle.h"
#include "../vsapmtools/vsapmtools_getopt.h"
#include "../vsapmtools/vsapmtools_signal.h"

#if defined( __GNUC__ ) && !defined( LIBVSAPM_DLL_IMPORT )
#include "../libvsapm/libvsapm_volume.h"
#endif

/* The main function of vsapminfo is renamed by the build, restore the name of the main function of this test program
 */
#undef main
#undef wmain

#if defined( WINAPI ) && !defined( __CYGWIN__ )
#define vsapm_test_tools_vsapminfo_close	_close
#define vsapm_test_tools_vsapminfo_dup		_dup
#define vsapm_test_tools_vsapminfo_dup2		_dup2
#define vsapm_test_tools_vsapminfo_fileno	_fileno
#else
#define vsapm_test_tools_vsapminfo_close	close
#define vsapm_test_tools_vsapminfo_dup		dup
#define vsapm_test_tools_vsapminfo_dup2		dup2
#define vsapm_test_tools_vsapminfo_fileno	fileno
#endif

#define VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE	8192

extern info_handle_t *vsapminfo_info_handle;
extern int vsapminfo_abort;

int vsapminfo_main(
     int argc,
     system_character_t * const argv[] );

void vsapminfo_signal_handler(
      vsapmtools_signal_t signal );

/* Redirects stdout and stderr into a temporary file
 * Returns the temporary file stream if successful or NULL on error
 */
FILE *vsapm_test_tools_vsapminfo_capture_start(
       int *stdout_descriptor,
       int *stderr_descriptor )
{
	FILE *capture_stream = NULL;

	capture_stream = tmpfile();

	if( capture_stream == NULL )
	{
		return( NULL );
	}
	fflush(
	 stdout );
	fflush(
	 stderr );

	*stdout_descriptor = vsapm_test_tools_vsapminfo_dup(
	                      1 );
	*stderr_descriptor = vsapm_test_tools_vsapminfo_dup(
	                      2 );

	if( ( *stdout_descriptor == -1 )
	 || ( *stderr_descriptor == -1 ) )
	{
		goto on_error;
	}
	if( vsapm_test_tools_vsapminfo_dup2(
	     vsapm_test_tools_vsapminfo_fileno(
	      capture_stream ),
	     1 ) == -1 )
	{
		goto on_error;
	}
	if( vsapm_test_tools_vsapminfo_dup2(
	     vsapm_test_tools_vsapminfo_fileno(
	      capture_stream ),
	     2 ) == -1 )
	{
		vsapm_test_tools_vsapminfo_dup2(
		 *stdout_descriptor,
		 1 );

		goto on_error;
	}
	return( capture_stream );

on_error:
	if( *stdout_descriptor != -1 )
	{
		vsapm_test_tools_vsapminfo_close(
		 *stdout_descriptor );

		*stdout_descriptor = -1;
	}
	if( *stderr_descriptor != -1 )
	{
		vsapm_test_tools_vsapminfo_close(
		 *stderr_descriptor );

		*stderr_descriptor = -1;
	}
	fclose(
	 capture_stream );

	return( NULL );
}

/* Restores stdout and stderr and reads the captured output
 */
void vsapm_test_tools_vsapminfo_capture_stop(
      FILE *capture_stream,
      int stdout_descriptor,
      int stderr_descriptor,
      char *output,
      size_t output_size )
{
	size_t read_count = 0;

	fflush(
	 stdout );
	fflush(
	 stderr );

	vsapm_test_tools_vsapminfo_dup2(
	 stdout_descriptor,
	 1 );
	vsapm_test_tools_vsapminfo_dup2(
	 stderr_descriptor,
	 2 );

	vsapm_test_tools_vsapminfo_close(
	 stdout_descriptor );
	vsapm_test_tools_vsapminfo_close(
	 stderr_descriptor );

	rewind(
	 capture_stream );

	read_count = fread(
	              output,
	              1,
	              output_size - 1,
	              capture_stream );

	output[ read_count ] = 0;

	fclose(
	 capture_stream );
}

/* Runs the main function of vsapminfo and captures its output
 * If attempts_before_fail is not NULL the corresponding test hook is set while running
 * Returns the exit code of vsapminfo, -1 on error or -2 if the test hook was not triggered
 */
int vsapm_test_tools_vsapminfo_run(
     int argument_count,
     system_character_t * const arguments[],
     int *attempts_before_fail,
     int number_of_attempts,
     char *output,
     size_t output_size )
{
	FILE *capture_stream  = NULL;
	int result            = 0;
	int stderr_descriptor = -1;
	int stdout_descriptor = -1;

	capture_stream = vsapm_test_tools_vsapminfo_capture_start(
	                  &stdout_descriptor,
	                  &stderr_descriptor );

	if( capture_stream == NULL )
	{
		return( -1 );
	}
	optind = 1;

	if( attempts_before_fail != NULL )
	{
		*attempts_before_fail = number_of_attempts;
	}
	result = vsapminfo_main(
	          argument_count,
	          arguments );

	if( attempts_before_fail != NULL )
	{
		if( *attempts_before_fail != -1 )
		{
			*attempts_before_fail = -1;

			result = -2;
		}
	}
	vsapm_test_tools_vsapminfo_capture_stop(
	 capture_stream,
	 stdout_descriptor,
	 stderr_descriptor,
	 output,
	 output_size );

	return( result );
}

/* Tests the vsapminfo main function
 * Returns 1 if successful or 0 if not
 */
int vsapm_test_tools_vsapminfo_main(
     void )
{
	system_character_t *arguments[ 5 ];
	char output[ VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE ];

	char *search_result = NULL;
	int result          = 0;

	arguments[ 0 ] = _SYSTEM_STRING( "vsapminfo" );

	/* Test the help option
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "-h" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          NULL,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	search_result = narrow_string_search_string(
	                 output,
	                 "Usage: vsapminfo",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	search_result = narrow_string_search_string(
	                 output,
	                 "bytes_per_sector",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test the version option
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "-V" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          NULL,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	search_result = narrow_string_search_string(
	                 output,
	                 "Copyright",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test an unsupported option
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "-Z" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          NULL,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	search_result = narrow_string_search_string(
	                 output,
	                 "Invalid argument: -Z",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	search_result = narrow_string_search_string(
	                 output,
	                 "Usage: vsapminfo",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test without source
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "-v" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          NULL,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	search_result = narrow_string_search_string(
	                 output,
	                 "Missing source image.",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	search_result = narrow_string_search_string(
	                 output,
	                 "Usage: vsapminfo",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test with a source that does not exist
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo_missing" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          NULL,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	search_result = narrow_string_search_string(
	                 output,
	                 "Unable to open source image.",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test with an unsupported number of bytes per sector
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "-b" );
	arguments[ 2 ] = _SYSTEM_STRING( "1000" );
	arguments[ 3 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo.raw" );

	result = vsapm_test_tools_vsapminfo_run(
	          4,
	          arguments,
	          NULL,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	search_result = narrow_string_search_string(
	                 output,
	                 "Unable to set bytes per sector.",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test with a source
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo.raw" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          NULL,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	search_result = narrow_string_search_string(
	                 output,
	                 "Bytes per sector\t: 512",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	search_result = narrow_string_search_string(
	                 output,
	                 "Number of partitions\t: 1",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	search_result = narrow_string_search_string(
	                 output,
	                 "MyHFS",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test with a source and the number of bytes per sector
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "-b" );
	arguments[ 2 ] = _SYSTEM_STRING( "512" );
	arguments[ 3 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo.raw" );

	result = vsapm_test_tools_vsapminfo_run(
	          4,
	          arguments,
	          NULL,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	search_result = narrow_string_search_string(
	                 output,
	                 "Bytes per sector\t: 512",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	search_result = narrow_string_search_string(
	                 output,
	                 "MyHFS",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	return( 1 );

on_error:
	return( 0 );
}

#if defined( HAVE_VSAPM_TEST_FUNCTION_HOOKS )

/* Tests the vsapminfo main function with setvbuf failing
 * Returns 1 if successful or 0 if not
 */
int vsapm_test_tools_vsapminfo_main_output_errors(
     void )
{
	system_character_t *arguments[ 5 ];
	char output[ VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE ];

	char *search_result = NULL;
	int result          = 0;

	arguments[ 0 ] = _SYSTEM_STRING( "vsapminfo" );

	/* Test with the initialization of the output settings failing
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo.raw" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          &vsapm_test_setvbuf_attempts_before_fail,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	/* The test hook is not triggered if the function is not intercepted
	 */
	if( result != -2 )
	{
		VSAPM_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		search_result = narrow_string_search_string(
		                 output,
		                 "Unable to initialize output settings.",
		                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

		VSAPM_TEST_ASSERT_IS_NOT_NULL(
		 "search_result",
		 search_result );
	}
	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	return( 1 );

on_error:
	return( 0 );
}

#endif /* defined( HAVE_VSAPM_TEST_FUNCTION_HOOKS ) */

#if defined( HAVE_VSAPM_TEST_MEMORY )

/* Tests the vsapminfo main function with malloc failing
 * Returns 1 if successful or 0 if not
 */
int vsapm_test_tools_vsapminfo_main_memory_errors(
     void )
{
	system_character_t *arguments[ 2 ];
	char output[ VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE ];

	char *search_result            = NULL;
	int info_handle_failure_tested = 0;
	int result                     = 0;
	int test_number                = 0;

	arguments[ 0 ] = _SYSTEM_STRING( "vsapminfo" );
	arguments[ 1 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo_missing" );

	/* The allocations that precede that of the info handle depend on the libraries that are used
	 */
	for( test_number = 0;
	     test_number < 64;
	     test_number++ )
	{
		result = vsapm_test_tools_vsapminfo_run(
		          2,
		          arguments,
		          &vsapm_test_malloc_attempts_before_fail,
		          test_number,
		          output,
		          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

		if( result == -2 )
		{
			break;
		}
		/* The source does not exist, hence vsapminfo fails regardless of the failing allocation
		 */
		VSAPM_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		VSAPM_TEST_ASSERT_IS_NULL(
		 "vsapminfo_info_handle",
		 vsapminfo_info_handle );

		search_result = narrow_string_search_string(
		                 output,
		                 "Unable to initialize info handle.",
		                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

		if( search_result != NULL )
		{
			info_handle_failure_tested = 1;
		}
	}
	/* No allocation fails if malloc is not intercepted
	 */
	if( test_number > 0 )
	{
		VSAPM_TEST_ASSERT_EQUAL_INT(
		 "info_handle_failure_tested",
		 info_handle_failure_tested,
		 1 );
	}

	return( 1 );

on_error:
	return( 0 );
}

#endif /* defined( HAVE_VSAPM_TEST_MEMORY ) */

#if defined( HAVE_VSAPM_TEST_RWLOCK_HOOK ) && defined( HAVE_LOCAL_LIBBFIO ) && defined( HAVE_LOCAL_LIBCDATA ) && defined( HAVE_LOCAL_LIBFCACHE ) && defined( HAVE_LOCAL_LIBFDATA )

/* Tests the vsapminfo main function with read/write lock functions failing
 * The order of the lock function calls depends on the libraries that are used
 * Returns 1 if successful or 0 if not
 */
int vsapm_test_tools_vsapminfo_main_lock_errors(
     void )
{
	system_character_t *arguments[ 5 ];
	char output[ VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE ];

	char *search_result = NULL;
	int result          = 0;

	arguments[ 0 ] = _SYSTEM_STRING( "vsapminfo" );

	/* Test with the retrieval of the bytes per sector failing
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo.raw" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          &vsapm_test_pthread_rwlock_rdlock_attempts_before_fail,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	/* The test hook is not triggered if the function is not intercepted
	 */
	if( result != -2 )
	{
		VSAPM_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		search_result = narrow_string_search_string(
		                 output,
		                 "Unable to print partitions information.",
		                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

		VSAPM_TEST_ASSERT_IS_NOT_NULL(
		 "search_result",
		 search_result );
	}
	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test with freeing the partition failing
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo.raw" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          &vsapm_test_pthread_rwlock_destroy_attempts_before_fail,
	          0,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	/* The test hook is not triggered if the function is not intercepted
	 */
	if( result != -2 )
	{
		VSAPM_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		search_result = narrow_string_search_string(
		                 output,
		                 "Unable to print partitions information.",
		                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

		VSAPM_TEST_ASSERT_IS_NOT_NULL(
		 "search_result",
		 search_result );
	}
	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test with closing the volume failing, in the third write lock grab
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo.raw" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          &vsapm_test_pthread_rwlock_wrlock_attempts_before_fail,
	          2,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	/* The test hook is not triggered if the function is not intercepted
	 */
	if( result != -2 )
	{
		VSAPM_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		search_result = narrow_string_search_string(
		                 output,
		                 "MyHFS",
		                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

		VSAPM_TEST_ASSERT_IS_NOT_NULL(
		 "search_result",
		 search_result );

		search_result = narrow_string_search_string(
		                 output,
		                 "Unable to close info handle.",
		                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

		VSAPM_TEST_ASSERT_IS_NOT_NULL(
		 "search_result",
		 search_result );
	}
	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	/* Test with freeing the info handle failing, in the destruction of the volume lock
	 */
	arguments[ 1 ] = _SYSTEM_STRING( "vsapm_test_tools_vsapminfo.raw" );

	result = vsapm_test_tools_vsapminfo_run(
	          2,
	          arguments,
	          &vsapm_test_pthread_rwlock_destroy_attempts_before_fail,
	          1,
	          output,
	          VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	/* The test hook is not triggered if the function is not intercepted
	 */
	if( result != -2 )
	{
		VSAPM_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		search_result = narrow_string_search_string(
		                 output,
		                 "MyHFS",
		                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

		VSAPM_TEST_ASSERT_IS_NOT_NULL(
		 "search_result",
		 search_result );

		search_result = narrow_string_search_string(
		                 output,
		                 "Unable to free info handle.",
		                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

		VSAPM_TEST_ASSERT_IS_NOT_NULL(
		 "search_result",
		 search_result );
	}
	VSAPM_TEST_ASSERT_IS_NULL(
	 "vsapminfo_info_handle",
	 vsapminfo_info_handle );

	return( 1 );

on_error:
	return( 0 );
}

#endif /* defined( HAVE_VSAPM_TEST_RWLOCK_HOOK ) && defined( HAVE_LOCAL_LIBBFIO ) && defined( HAVE_LOCAL_LIBCDATA ) && defined( HAVE_LOCAL_LIBFCACHE ) && defined( HAVE_LOCAL_LIBFDATA ) */

/* Tests the vsapminfo_signal_handler function
 * Returns 1 if successful or 0 if not
 */
int vsapm_test_tools_vsapminfo_signal_handler(
     void )
{
	char output[ VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE ];

	libcerror_error_t *error = NULL;
	FILE *capture_stream     = NULL;
	int result               = 0;
	int stderr_descriptor    = -1;
	int stdout_descriptor    = -1;

#if defined( __GNUC__ ) && !defined( LIBVSAPM_DLL_IMPORT ) && ( !defined( WINAPI ) || defined( __CYGWIN__ ) )
	libvsapm_io_handle_t *io_handle = NULL;
	char *search_result             = NULL;
#endif

	/* Initialize test
	 */
	result = info_handle_initialize(
	          &vsapminfo_info_handle,
	          &error );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcnotify_stream_set(
	          stderr,
	          &error );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	vsapminfo_abort = 0;

	/* Test the signal handler, which closes stdin
	 */
	capture_stream = vsapm_test_tools_vsapminfo_capture_start(
	                  &stdout_descriptor,
	                  &stderr_descriptor );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "capture_stream",
	 capture_stream );

	/* Make sure that file descriptor 0 is open
	 */
	vsapm_test_tools_vsapminfo_dup2(
	 1,
	 0 );

	vsapminfo_signal_handler(
	 0 );

	vsapm_test_tools_vsapminfo_capture_stop(
	 capture_stream,
	 stdout_descriptor,
	 stderr_descriptor,
	 output,
	 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "vsapminfo_abort",
	 vsapminfo_abort,
	 1 );

	vsapminfo_abort = 0;

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "abort",
	 vsapminfo_info_handle->abort,
	 1 );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "output_length",
	 (int) narrow_string_length(
	        output ),
	 0 );

	/* Closing a file descriptor that is not open invokes the invalid parameter handler of the MSVC runtime
	 */
#if defined( __GNUC__ ) && !defined( LIBVSAPM_DLL_IMPORT ) && ( !defined( WINAPI ) || defined( __CYGWIN__ ) )

	/* Test the signal handler with info_handle_signal_abort and closing stdin failing
	 */
	/* Open file descriptor 0 again so that the temporary file cannot be assigned to it
	 */
	vsapm_test_tools_vsapminfo_dup2(
	 1,
	 0 );

	capture_stream = vsapm_test_tools_vsapminfo_capture_start(
	                  &stdout_descriptor,
	                  &stderr_descriptor );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "capture_stream",
	 capture_stream );

	io_handle = ( (libvsapm_internal_volume_t *) vsapminfo_info_handle->input_volume )->io_handle;
	( (libvsapm_internal_volume_t *) vsapminfo_info_handle->input_volume )->io_handle = NULL;

	/* Close file descriptor 0 so that closing it in the signal handler fails
	 */
	vsapm_test_tools_vsapminfo_close(
	 0 );

	vsapminfo_signal_handler(
	 0 );

	( (libvsapm_internal_volume_t *) vsapminfo_info_handle->input_volume )->io_handle = io_handle;
	io_handle = NULL;

	vsapm_test_tools_vsapminfo_capture_stop(
	 capture_stream,
	 stdout_descriptor,
	 stderr_descriptor,
	 output,
	 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	search_result = narrow_string_search_string(
	                 output,
	                 "unable to signal info handle to abort.",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	search_result = narrow_string_search_string(
	                 output,
	                 "unable to close stdin.",
	                 VSAPM_TEST_TOOLS_VSAPMINFO_OUTPUT_SIZE );

	VSAPM_TEST_ASSERT_IS_NOT_NULL(
	 "search_result",
	 search_result );

	vsapminfo_abort = 0;

#endif /* defined( __GNUC__ ) && !defined( LIBVSAPM_DLL_IMPORT ) && ( !defined( WINAPI ) || defined( __CYGWIN__ ) ) */

	/* Clean up
	 */
	result = info_handle_free(
	          &vsapminfo_info_handle,
	          &error );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( vsapminfo_info_handle != NULL )
	{
		info_handle_free(
		 &vsapminfo_info_handle,
		 NULL );
	}
	return( 0 );
}

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc VSAPM_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] VSAPM_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc VSAPM_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] VSAPM_TEST_ATTRIBUTE_UNUSED )
#endif
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	VSAPM_TEST_UNREFERENCED_PARAMETER( argc )
	VSAPM_TEST_UNREFERENCED_PARAMETER( argv )

	result = vsapm_test_write_apm_volume_file(
	          "vsapm_test_tools_vsapminfo.raw",
	          4096,
	          512,
	          &error );

	VSAPM_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	VSAPM_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	VSAPM_TEST_RUN(
	 "vsapminfo_main",
	 vsapm_test_tools_vsapminfo_main );

#if defined( HAVE_VSAPM_TEST_FUNCTION_HOOKS )

	VSAPM_TEST_RUN(
	 "vsapminfo_main_output_errors",
	 vsapm_test_tools_vsapminfo_main_output_errors );

#endif /* defined( HAVE_VSAPM_TEST_FUNCTION_HOOKS ) */

#if defined( HAVE_VSAPM_TEST_MEMORY )

	VSAPM_TEST_RUN(
	 "vsapminfo_main_memory_errors",
	 vsapm_test_tools_vsapminfo_main_memory_errors );

#endif /* defined( HAVE_VSAPM_TEST_MEMORY ) */

#if defined( HAVE_VSAPM_TEST_RWLOCK_HOOK ) && defined( HAVE_LOCAL_LIBBFIO ) && defined( HAVE_LOCAL_LIBCDATA ) && defined( HAVE_LOCAL_LIBFCACHE ) && defined( HAVE_LOCAL_LIBFDATA )

	VSAPM_TEST_RUN(
	 "vsapminfo_main_lock_errors",
	 vsapm_test_tools_vsapminfo_main_lock_errors );

#endif /* defined( HAVE_VSAPM_TEST_RWLOCK_HOOK ) && defined( HAVE_LOCAL_LIBBFIO ) && defined( HAVE_LOCAL_LIBCDATA ) && defined( HAVE_LOCAL_LIBFCACHE ) && defined( HAVE_LOCAL_LIBFDATA ) */

	/* Run last since the signal handler closes stdin
	 */
	VSAPM_TEST_RUN(
	 "vsapminfo_signal_handler",
	 vsapm_test_tools_vsapminfo_signal_handler );

	remove(
	 "vsapm_test_tools_vsapminfo.raw" );

	return( EXIT_SUCCESS );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	remove(
	 "vsapm_test_tools_vsapminfo.raw" );

	return( EXIT_FAILURE );
}

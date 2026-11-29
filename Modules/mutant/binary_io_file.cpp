#include "binary_io_file.h"
#include "types_ios.h"

namespace mutant
{
  file_input::file_input( std::string const& name )
  :  mFile( fopen( name.c_str(), "rb" ) )
  {
    if( !mFile ) {
      throw EIoError( IO_NOFILE, "Failed to open `" + name + "' for reading" );
    }
  }

  file_input::~file_input() {
    fclose( mFile );
  }

  void file_input::read( void* dest, size_t n, int* wasRead )
  {
    size_t const done = fread( dest, 1, n, mFile );
    if( wasRead ) {
      *wasRead = static_cast<int>( done );
    }
    if( done == 0 && n != 0 ) {
      if( feof( mFile ) ) {
        throw EIoEof();
      }
      throw EIoError( IO_ERROR, std::string("Failed to read `") + n + "' bytes from file" );
    }
  }

  file_output::file_output( std::string const& name )
  :  mFile( fopen( name.c_str(), "wb" ) )
  {
    if( !mFile ) {
      throw EIoError( IO_NOFILE, "Failed to open `" + name + "' for writing" );
    }
  }

  file_output::~file_output() {
    fclose( mFile );
  }

  void file_output::write( void const* src, size_t n, int* wasWritten )
  {
    size_t const done = fwrite( src, 1, n, mFile );
    if( wasWritten ) {
      *wasWritten = static_cast<int>( done );
    }
    if( done != n ) {
      throw EIoError( IO_ERROR, std::string("Failed to write `") + n + "' bytes to file" );
    }
  }
}

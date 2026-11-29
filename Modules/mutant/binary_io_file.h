#ifndef MUTANT_BINARY_IO_FILE_H_
#define MUTANT_BINARY_IO_FILE_H_

#include "cfg.h"

#include <stdio.h>
#include <string>
#include "binary_io.h"

namespace mutant
{
  class file_input : public binary_input
  {
  public:
    explicit file_input( std::string const& name );
    ~file_input();
    virtual void read( void* dest, size_t n, int* wasRead );

  private:
    file_input( file_input const& );
    file_input& operator=( file_input const& );

    FILE*  mFile;
  };

  class file_output : public binary_output
  {
  public:
    explicit file_output( std::string const& name );
    ~file_output();
    virtual void write( void const* src, size_t n, int* wasWritten );

  private:
    file_output( file_output const& );
    file_output& operator=( file_output const& );

    FILE*  mFile;
  };
}

#endif // MUTANT_BINARY_IO_FILE_H_

#include "reassembler.hh"
#include <algorithm>
using namespace std;

// Insert a new substring to be reassembled into a ByteStream
/*ByteStream 里面已经缓存的字节
  +
  Reassembler 里面暂存的乱序字节
  <= capacity
*/
// 可接收范围：[first_unassembled, first_unacceptable)
void Reassembler::insert( uint64_t first_index, string data, bool is_last_substring, Writer& output )
{
  // Your code here.
  if ( is_last_substring ) {
    has_eof_ = true;
    eof_index = first_index + data.size();
  }
  uint64_t first_unassemble = output.bytes_pushed();
  uint64_t first_unacceptable = output.bytes_pushed() + output.available_capacity();
  uint64_t seg_start = first_index;
  uint64_t seg_end = first_index + data.size();

  uint64_t keep_start = max( seg_start, first_unassemble );
  uint64_t keep_end = min( seg_end, first_unacceptable );

  if ( keep_start < keep_end ) {
    size_t offset = keep_start - seg_start;
    size_t len = keep_end - keep_start;

    data = data.substr( offset, len );
    first_index = keep_start;

    // [first_index, first_index + data]
    string new_data = data;
    uint64_t new_start = first_index;
    uint64_t new_end = new_start + new_data.size();

    auto it = pending.lower_bound( new_start );
    if ( it != pending.begin() ) {
      --it;
    }

    while ( it != pending.end() ) {
      uint64_t old_start = it->first;
      uint64_t old_end = old_start + it->second.size();
      string old_data = it->second;

      if ( old_end < new_start ) {
        ++it;
        continue;
      }

      if ( old_start > new_end ) {
        break;
      }

      uint64_t merged_start = min( old_start, new_start );
      uint64_t merged_end = max( old_end, new_end );
      string merged( merged_end - merged_start, '\0' );
      std::copy( old_data.begin(), old_data.end(), merged.begin() + ( old_start - merged_start ) );
      std::copy( new_data.begin(), new_data.end(), merged.begin() + ( new_start - merged_start ) );

      new_start = merged_start;
      new_end = merged_end;
      new_data = merged;

      it = pending.erase( it );
    }
    pending[new_start] = new_data;
  }

  while ( pending.find( output.bytes_pushed() ) != pending.end() ) {
    string str = pending[output.bytes_pushed()];
    pending.erase( output.bytes_pushed() );
    output.push( str );
    // bytes_pushed = output.bytes_pushed();
  }

  if ( has_eof_ && output.bytes_pushed() == eof_index ) {
    output.close();
  }
}

// How many bytes are stored in the Reassembler itself?
// This function is for testing only; don't add extra state to support it.
uint64_t Reassembler::bytes_pending() const
{
  // Your code here.
  uint64_t total = 0;
  for ( const auto& [start, str] : pending ) {
    total += str.size();
  }
  return total;
}

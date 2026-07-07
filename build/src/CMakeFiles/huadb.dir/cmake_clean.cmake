file(REMOVE_RECURSE
  "../lib/libhuadb.a"
  "../lib/libhuadb.pdb"
)

# Per-language clean rules from dependency scanning.
foreach(lang CXX)
  include(CMakeFiles/huadb.dir/cmake_clean_${lang}.cmake OPTIONAL)
endforeach()

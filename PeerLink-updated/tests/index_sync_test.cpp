#include "storage/index_sync.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace peerlink::storage;

    PeerIndex host_index;
    FileIndexEntry f1;
    f1.file_id = "doc-1";
    f1.file_name = "notes.pdf";
    f1.total_size = 2048;
    f1.chunks = {
        {"c0", 0, {"p1", "p2"}},
        {"c1", 1, {"p2", "p3"}}
    };
    host_index.upsert_file(f1);

    FileIndexEntry f2;
    f2.file_id = "doc-2";
    f2.file_name = "slides.pptx";
    f2.total_size = 4096;
    f2.chunks = {
        {"c2", 0, {"p1", "p3"}}
    };
    host_index.upsert_file(f2);

    auto wire = encode_index_sync(host_index);

    PeerIndex joiner_index;
    assert(!joiner_index.has_file("doc-1"));
    apply_index_sync(joiner_index, wire);

    assert(joiner_index.has_file("doc-1"));
    assert(joiner_index.has_file("doc-2"));
    assert(joiner_index.has_complete_chunks_for("doc-1", 2));
    assert(joiner_index.has_complete_chunks_for("doc-2", 1));
    assert(joiner_index.files.at("doc-1").chunks[0].holder_peer_ids[0] == "p1");
    assert(joiner_index.files.at("doc-1").chunks[0].holder_peer_ids[1] == "p2");

    std::cout << "TC-13 index sync tests passed\n";
    return 0;
}

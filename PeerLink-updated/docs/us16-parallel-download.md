# US-16: Parallel Download Scheduler

## Objective
Download file chunks from at least two peers in parallel.

## Implementation
- Multiple C++17 worker threads.
- Chunk scheduling using an atomic work index.
- SHA-256 verification of received chunks.
- Retry using alternative chunk holders.
- Ordered file reconstruction.
- CHUNK_REQUEST and CHUNK_DATA payload codecs.

## Acceptance Criteria
- At least two distinct peers.
- Concurrent chunk downloads.
- Throughput target: at least 1 MB/s.

## Testing
TC-15 checks worker concurrency, two-peer selection,
file reconstruction, SHA-256, and payload codecs.

The current test uses simulated peer responses.
Measured simulated throughput is not evidence of
real network throughput.

## Remaining Integration
Connect the fetcher to PeerLink's UDP transport.
Implement actual CHUNK_REQUEST and CHUNK_DATA handlers.
Fragment large chunks to fit the transport packet limit.
Run a real three-peer acceptance test and record throughput.

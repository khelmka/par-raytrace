# Parallel Algorithms: Ray-Tracing

## Building
To build from source, run the following set of commands:
```sh
cd par-raytrace

git submodule update --init

mkdir build
cmake --preset default
cmake --build build
```

To run the program with the default job assignment algorithm:
```sh
cd build
./raytrace.exe
```

This program contains 3 multithreaded job assignment schemes: (see: [JobAssignmentScheme.h](cpp\prt\Job\JobAssignmentScheme.h))

## Dynamic Job Assignment Scheme
* Dynamic: (default) contains a large array of job desciptions with tasks that describe a cache-line aligned region of pixels for each worker thread fill in with a raytrace result. The worker threads continuously pull from this array until all pending tasks are completed. Threads are only destroyed at program termination so that the overhead of requesting threads from the OS is avoided. This strategy is also employed in the following two schemes.
- The dynamic algorithm can be accessed via
```sh
./raytrace.exe --dynamic
```

## Static Job Assignment Scheme
* Static: the image region is divided into relatively equal square or rectangular regions based on the number of worker threads. The number of availale worker threads is derived from the `std::thread::hardware_concurrency` variable at runtime. Using this number of worker threads, the image region is evenly divided such that each worker thread is given an appropximately equal amount of work, though this may vary depending on how many ray-traceable objects are within each region.

- The mixed algorithm can be accessed via
```sh
./raytrace.exe --mixed
```

## Mixed Job Assignment Scheme
* Mixed: this schema employs a multipasspass. In the first pass, a hit buffer is constucted to that maps each pixel and its associated raycast to a boolean of whether that ray intersects any object in the scene. Using this hit buffer, a quadtree algorithm divides the space into smaller region such that no more than 256or rays with collisions are contained within that region. This is the task queue, which is then ordered by the number of colliding rays in that region. The result is that threads will first render the regions with the most collidable objects. In the second pass, an approach similar to the dynamic rendering scheme is used to pull tasks from this ordered, priority tasks queue to render the full image.
- The static algorithm can be accessed via
```sh
./raytrace.exe --static
```

## Visualization
To best visualize each of these algorithms in action, I would first recommended to enable refraction, (which is significantly slower than standard reflection), bump the maximum depth value up a few, and switch to a complicated scenes from the scenes list (eg. Spiral Scene).
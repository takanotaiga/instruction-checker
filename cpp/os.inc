    // Each OS case runs in its own worker. No network endpoints or durable files.
    RUN(os.process.pid.positive, []() -> bool { return getpid() > 0; }),
    RUN(os.process.parent.valid, []() -> bool { return getppid() > 0; }),
    RUN(os.process.uname.machine,
        []() -> bool {
          struct utsname u{};
          return uname(&u) == 0 && u.machine[0] != 0;
        }),
    RUN(os.process.rusage.self,
        []() -> bool {
          struct rusage r{};
          return getrusage(RUSAGE_SELF, &r) == 0 && r.ru_utime.tv_sec >= 0;
        }),
    RUN(os.process.rlimit.files,
        []() -> bool {
          struct rlimit r{};
          return !getrlimit(RLIMIT_NOFILE, &r) && r.rlim_cur <= r.rlim_max;
        }),
    RUN(os.scheduler.yield.current, []() -> bool { return sched_yield() == 0; }),
    RUN(os.scheduler.cpus.online, []() -> bool { return sysconf(_SC_NPROCESSORS_ONLN) > 0; }),
    RUN(os.clock.monotonic.non_decreasing, []() -> bool { return clock_works(CLOCK_MONOTONIC); }),
    RUN(os.clock.process_cpu.non_decreasing,
        []() -> bool { return clock_works(CLOCK_PROCESS_CPUTIME_ID); }),
    RUN(os.clock.thread_cpu.non_decreasing,
        []() -> bool { return clock_works(CLOCK_THREAD_CPUTIME_ID); }),
    RUN(os.clock.realtime.valid,
        []() -> bool {
          timespec t{};
          return clock_gettime(CLOCK_REALTIME, &t) == 0 && t.tv_sec > 0;
        }),
    RUN(os.clock.resolution.positive,
        []() -> bool {
          timespec t{};
          return !clock_getres(CLOCK_MONOTONIC, &t) && (t.tv_sec > 0 || t.tv_nsec > 0);
        }),
    RUN(os.clock.nanosleep.short,
        []() -> bool {
          timespec d{0, 1000000};
          return nanosleep(&d, nullptr) == 0;
        }),
    RUN(os.memory.page_size.power_of_two,
        []() -> bool {
          auto n = sysconf(_SC_PAGESIZE);
          return n > 0 && !(n & (n - 1));
        }),
    RUN(os.memory.mmap.zeroed,
        []() -> bool {
          Page p;
          if (p.ptr == MAP_FAILED)
            return false;
          auto data = static_cast<volatile uint8_t *>(p.ptr);
          for (size_t i = 0; i < p.bytes; i++)
            if (data[i] != 0)
              return false;
          return true;
        }),
    RUN(os.memory.mmap.page_end,
        []() -> bool {
          Page p;
          if (p.ptr == MAP_FAILED)
            return false;
          auto data = static_cast<volatile uint8_t *>(p.ptr);
          data[p.bytes - 1] = 42;
          return data[0] == 0 && data[p.bytes - 1] == 42;
        }),
    RUN(os.memory.mprotect.read_only,
        []() -> bool {
          Page p;
          if (p.ptr == MAP_FAILED)
            return false;
          auto data = static_cast<volatile uint8_t *>(p.ptr);
          *data = 37;
          return mprotect(p.ptr, p.bytes, PROT_READ) == 0 && *data == 37;
        }),
    RUN(os.memory.mprotect.none_restore,
        []() -> bool {
          Page p;
          if (p.ptr == MAP_FAILED)
            return false;
          auto data = static_cast<volatile uint8_t *>(p.ptr);
          *data = 11;
          if (mprotect(p.ptr, p.bytes, PROT_NONE) ||
              mprotect(p.ptr, p.bytes, PROT_READ | PROT_WRITE))
            return false;
          *data = *data + 1;
          return *data == 12;
        }),
    RUN(os.memory.munmap.release,
        []() -> bool {
          Page p;
          if (p.ptr == MAP_FAILED || munmap(p.ptr, p.bytes))
            return false;
          p.ptr = MAP_FAILED;
          return true;
        }),
    RUN(os.memory.msync.shared_file,
        []() -> bool {
          auto f = std::tmpfile();
          if (!f)
            return false;
          auto fd = fileno(f);
          size_t n = sysconf(_SC_PAGESIZE);
          if (ftruncate(fd, n)) {
            fclose(f);
            return false;
          }
          auto m = mmap(nullptr, n, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
          if (m == MAP_FAILED) {
            fclose(f);
            return false;
          }
          *static_cast<char *>(m) = 'z';
          char c;
          bool ok = !msync(m, n, MS_SYNC) && pread(fd, &c, 1, 0) == 1 && c == 'z';
          munmap(m, n);
          fclose(f);
          return ok;
        }),
    RUN(os.signal.sigaction.thread,
        []() -> bool {
          struct sigaction a{};
          a.sa_handler = notify;
          sigemptyset(&a.sa_mask);
          return !sigaction(SIGUSR1, &a, nullptr) && !pthread_kill(pthread_self(), SIGUSR1) &&
                 notified == SIGUSR1;
        }),
    RUN(os.signal.block.pending,
        []() -> bool {
          sigset_t s, p;
          sigemptyset(&s);
          sigaddset(&s, SIGUSR2);
          if (pthread_sigmask(SIG_BLOCK, &s, nullptr) || raise(SIGUSR2) || sigpending(&p))
            return false;
          return sigismember(&p, SIGUSR2) == 1;
        }),
    RUN(os.thread.pthread.return_value,
        []() -> bool {
          pthread_t t;
          int value = 7;
          void *out = nullptr;
          if (pthread_create(
                  &t, nullptr,
                  [](void *x) -> void * {
                    ++*static_cast<int *>(x);
                    return x;
                  },
                  &value))
            return false;
          return !pthread_join(t, &out) && out == &value && value == 8;
        }),
    RUN(os.thread.tls.key,
        []() -> bool {
          pthread_key_t k;
          int v = 17;
          if (pthread_key_create(&k, nullptr))
            return false;
          bool ok = !pthread_setspecific(k, &v) && pthread_getspecific(k) == &v;
          return !pthread_key_delete(k) && ok;
        }),
    RUN(os.thread.mutex.busy,
        []() -> bool {
          pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
          if (pthread_mutex_lock(&m))
            return false;
          int r = pthread_mutex_trylock(&m);
          pthread_mutex_unlock(&m);
          pthread_mutex_destroy(&m);
          return r == EBUSY;
        }),
    RUN(os.io.pipe.transfer,
        []() -> bool {
          Fds f;
          char c;
          return pipe_ready(f.fd) && read(f.fd[0], &c, 1) == 1 && c == 'x';
        }),
    RUN(os.io.pipe.nonblocking,
        []() -> bool {
          Fds f;
          if (pipe(f.fd) || fcntl(f.fd[0], F_SETFL, O_NONBLOCK))
            return false;
          char c;
          return read(f.fd[0], &c, 1) == -1 && (errno == EAGAIN || errno == EWOULDBLOCK);
        }),
    RUN(os.io.dup.read,
        []() -> bool {
          Fds f;
          if (!pipe_ready(f.fd))
            return false;
          int n = dup(f.fd[0]);
          char c;
          bool ok = n >= 0 && read(n, &c, 1) == 1 && c == 'x';
          if (n >= 0)
            close(n);
          return ok;
        }),
    RUN(os.io.poll.readable,
        []() -> bool {
          Fds f;
          if (!pipe_ready(f.fd))
            return false;
          pollfd p{f.fd[0], POLLIN, 0};
          return poll(&p, 1, 100) == 1 && (p.revents & POLLIN);
        }),
    RUN(os.io.socketpair.local,
        []() -> bool {
          Fds f;
          if (socketpair(AF_UNIX, SOCK_STREAM, 0, f.fd))
            return false;
          char b[3];
          return send(f.fd[0], "abc", 3, 0) == 3 && recv(f.fd[1], b, 3, MSG_WAITALL) == 3 &&
                 !memcmp(b, "abc", 3);
        }),
    RUN(os.io.writev.readv,
        []() -> bool {
          Fds f;
          if (pipe(f.fd))
            return false;
          char x[] = "abc", y[3]{};
          iovec in[] = {{x, 2}, {x + 2, 1}}, out[] = {{y, 1}, {y + 1, 2}};
          return writev(f.fd[1], in, 2) == 3 && readv(f.fd[0], out, 2) == 3 && !memcmp(x, y, 3);
        }),
#ifdef __linux__
    RUN(os.linux.eventfd.counter,
        []() -> bool {
          Fds f;
          int n = f.fd[0] = eventfd(3, EFD_CLOEXEC);
          eventfd_t v;
          return n >= 0 && !eventfd_write(n, 4) && !eventfd_read(n, &v) && v == 7;
        }),
    RUN(os.linux.epoll.readable,
        []() -> bool {
          Fds f, e;
          if (!pipe_ready(f.fd))
            return false;
          int n = e.fd[0] = epoll_create1(EPOLL_CLOEXEC);
          epoll_event p{};
          p.events = EPOLLIN;
          p.data.fd = f.fd[0];
          return n >= 0 && !epoll_ctl(n, EPOLL_CTL_ADD, f.fd[0], &p) &&
                 epoll_wait(n, &p, 1, 100) == 1 && p.data.fd == f.fd[0] && (p.events & EPOLLIN);
        }),
    RUN(os.linux.timerfd.expire,
        []() -> bool {
          Fds f;
          int n = f.fd[0] = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
          itimerspec t{};
          t.it_value.tv_nsec = 1000000;
          uint64_t count;
          return n >= 0 && !timerfd_settime(n, 0, &t, nullptr) &&
                 read(n, &count, sizeof count) == sizeof count && count == 1;
        }),
#elif defined(__APPLE__)
RUN(os.macos.kqueue.readable, []()->bool { Fds f,k;if(!pipe_ready(f.fd))return false;int n=k.fd[0]=kqueue();struct kevent in{},out{};EV_SET(&in,f.fd[0],EVFILT_READ,EV_ADD,0,0,nullptr);timespec t{0,100000000};return n>=0&&kevent(n,&in,1,&out,1,&t)==1&&out.filter==EVFILT_READ&&out.data==1; }),
RUN(os.macos.mach_absolute_time.monotonic, []()->bool { auto a=mach_absolute_time();return mach_absolute_time()>=a; }),
RUN(os.macos.mach_timebase_info.valid, []()->bool { mach_timebase_info_data_t t{};return mach_timebase_info(&t)==KERN_SUCCESS&&t.numer&&t.denom; }),
#endif

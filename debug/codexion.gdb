set pagination off
set debuginfod enabled off
set print pretty on
set print thread-events on
set breakpoint pending on

define inspect-coder
  if $argc == 0
    printf "usage: inspect-coder CODER_POINTER\n"
  else
    set $coder = (t_coder *)$arg0
    printf "coder %zu\n", $coder->id
    print $coder->state
    print *$coder
    print *$coder->left_dongle
    print *$coder->right_dongle
  end
end
document inspect-coder
Print a coder and both adjacent dongles.
Example: inspect-coder argument
end

define inspect-dongle
  if $argc == 0
    printf "usage: inspect-dongle DONGLE_POINTER\n"
  else
    set $dongle = (t_dongle *)$arg0
    print *$dongle
  end
end
document inspect-dongle
Print a dongle's protected state.
end

define inspect-simulation
  if $argc == 0
    printf "usage: inspect-simulation SIMULATION_POINTER\n"
  else
    set $simulation = (t_simulation *)$arg0
    print *$simulation
  end
end
document inspect-simulation
Print shared simulation state. This also applies to a future monitor thread.
end

define all-stacks
  thread apply all backtrace
end
document all-stacks
Print the stack trace of every thread.
end

break coder_routine
commands
  set scheduler-locking step
end

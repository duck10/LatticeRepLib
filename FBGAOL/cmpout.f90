! cmpout -- compare two FBGAOL output files, tolerating small numeric
! differences between compilers.
!
!   usage: cmpout expected_file actual_file
!
! The files must have the same number of lines and the same number of
! blank-separated tokens on each line.  Two tokens match if they are
! identical text, or if both are numbers that agree to within
! abs 2.0e-3 + rel 1.0e-3.  Exit status 0 = match, 1 = mismatch.
program cmpout
  implicit none
  integer, parameter :: LINELEN = 4096
  character(len=LINELEN) :: fa, fb, la, lb
  integer :: ua, ub, ia, ib, nline, nmis, ntok
  logical :: done_a, done_b
  call get_command_argument(1, fa)
  call get_command_argument(2, fb)
  if (len_trim(fa) == 0 .or. len_trim(fb) == 0) then
    write(*,'(A)') 'usage: cmpout expected_file actual_file'
    stop 2
  end if
  open(newunit=ua, file=trim(fa), status='old', action='read', iostat=ia)
  open(newunit=ub, file=trim(fb), status='old', action='read', iostat=ib)
  if (ia /= 0 .or. ib /= 0) then
    write(*,'(A)') 'cmpout: cannot open input files'
    stop 2
  end if
  nline = 0
  nmis = 0
  do
    read(ua,'(A)',iostat=ia) la
    read(ub,'(A)',iostat=ib) lb
    done_a = (ia /= 0)
    done_b = (ib /= 0)
    if (done_a .and. done_b) exit
    nline = nline + 1
    if (done_a .neqv. done_b) then
      write(*,'(A,I0)') 'cmpout: files differ in length at line ', nline
      stop 1
    end if
    if (.not. same_line(la, lb)) then
      nmis = nmis + 1
      if (nmis <= 5) then
        write(*,'(A,I0,A)') 'cmpout: line ', nline, ' differs'
        write(*,'(A)') '  expected: ' // trim(la)
        write(*,'(A)') '  actual:   ' // trim(lb)
      end if
    end if
  end do
  ntok = nmis
  if (ntok > 0) then
    write(*,'(A,I0,A)') 'cmpout: ', ntok, ' line(s) differ'
    stop 1
  end if
contains
  logical function same_line(a, b)
    character(len=*), intent(in) :: a, b
    integer :: pa, pb, sa, ea, sb, eb
    pa = 1
    pb = 1
    same_line = .true.
    do
      call next_token(a, pa, sa, ea)
      call next_token(b, pb, sb, eb)
      if (sa == 0 .and. sb == 0) return
      if (sa == 0 .or. sb == 0) then
        same_line = .false.
        return
      end if
      if (.not. same_token(a(sa:ea), b(sb:eb))) then
        same_line = .false.
        return
      end if
    end do
  end function same_line

  subroutine next_token(s, p, st, en)
    character(len=*), intent(in) :: s
    integer, intent(inout) :: p
    integer, intent(out) :: st, en
    integer :: n
    n = len_trim(s)
    st = 0
    en = 0
    do while (p <= n)
      if (s(p:p) /= ' ' .and. s(p:p) /= char(9)) exit
      p = p + 1
    end do
    if (p > n) return
    st = p
    do while (p <= n)
      if (s(p:p) == ' ' .or. s(p:p) == char(9)) exit
      p = p + 1
    end do
    en = p - 1
  end subroutine next_token

  logical function looks_numeric(t)
    character(len=*), intent(in) :: t
    character(len=1) :: c1, cn
    c1 = t(1:1)
    cn = t(len(t):len(t))
    looks_numeric = (index('0123456789+-.', c1) > 0) .and. (index('0123456789.', cn) > 0)
  end function looks_numeric

  logical function same_token(t1, t2)
    character(len=*), intent(in) :: t1, t2
    double precision :: x1, x2
    integer :: i1, i2
    same_token = (t1 == t2)
    if (same_token) return
    if (.not. (looks_numeric(t1) .and. looks_numeric(t2))) return
    read(t1,*,iostat=i1) x1
    read(t2,*,iostat=i2) x2
    if (i1 /= 0 .or. i2 /= 0) return
    same_token = abs(x1 - x2) <= 2.0d-3 + 1.0d-3 * max(abs(x1), abs(x2))
  end function same_token
end program cmpout

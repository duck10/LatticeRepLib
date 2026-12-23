!  lexorder.f90
!  It returns -1, 0, or +1, and has two optional switches:
!- "natural": digit runs compare by numeric value, so "file2" sorts 
!  before "file10". The comparison is done on the digit strings, 
! so it can''t overflow.
!- "nocase": case-insensitive comparison.
!
! "fortran"
!  lexorder.f90  -- free-form, Fortran 95 compatible
module lexorder_mod
  implicit none
  private
  public :: lexcmp

contains

  pure logical function isdig(c)
    integer, intent(in) :: c
    isdig = (c >= 48 .and. c <= 57)
  end function isdig

  pure integer function fold(c, dofold)
    integer, intent(in) :: c
    logical, intent(in) :: dofold
    fold = c
    if (dofold) then
      if (c >= 97 .and. c <= 122) fold = c - 32
    end if
  end function fold

  !> Compare strings a and b.  Returns -1 if a<b, 0 if equal, +1 if a>b.
  !> Trailing blanks are ignored (as in standard Fortran comparisons).
  pure integer function lexcmp(a, b, natural, nocase) result(r)
    character(len=*), intent(in)           :: a, b
    logical,          intent(in), optional :: natural, nocase
    integer :: i, j, la, lb, ca, cb, k
    integer :: si, sj, ei, ej, ni, nj
    logical :: nat, dofold

    nat    = .false.
    dofold = .false.
    if (present(natural)) nat    = natural
    if (present(nocase))  dofold = nocase

    r  = 0
    la = len_trim(a)
    lb = len_trim(b)
    i  = 1
    j  = 1

    do
      if (i > la .or. j > lb) exit

      ca = iachar(a(i:i))
      cb = iachar(b(j:j))

      if (nat .and. isdig(ca) .and. isdig(cb)) then
        ! --- numeric run in a: skip leading zeros, find end of run
        si = i
        do
          if (si > la) exit
          if (a(si:si) /= '0') exit
          si = si + 1
        end do
        ei = si
        do
          if (ei > la) exit
          if (.not. isdig(iachar(a(ei:ei)))) exit
          ei = ei + 1
        end do
        ! --- numeric run in b
        sj = j
        do
          if (sj > lb) exit
          if (b(sj:sj) /= '0') exit
          sj = sj + 1
        end do
        ej = sj
        do
          if (ej > lb) exit
          if (.not. isdig(iachar(b(ej:ej)))) exit
          ej = ej + 1
        end do

        ni = ei - si
        nj = ej - sj
        if (ni /= nj) then            ! more significant digits => larger
          if (ni < nj) then
            r = -1
          else
            r = 1
          end if
          return
        end if
        do k = 0, ni - 1              ! same length: digit-by-digit
          ca = iachar(a(si+k:si+k))
          cb = iachar(b(sj+k:sj+k))
          if (ca /= cb) then
            if (ca < cb) then
              r = -1
            else
              r = 1
            end if
            return
          end if
        end do
        i = ei
        j = ej
      else
        ca = fold(ca, dofold)
        cb = fold(cb, dofold)
        if (ca /= cb) then
          if (ca < cb) then
            r = -1
          else
            r = 1
          end if
          return
        end if
        i = i + 1
        j = j + 1
      end if
    end do

    ! one string is a prefix of the other: the longer one sorts after
    if (i <= la) then
      r = 1
    else if (j <= lb) then
      r = -1
    else
      r = 0
    end if
  end function lexcmp

end module lexorder_mod
!
! Usage:
!
!"fortran"
! use lexorder_mod
! print *, lexcmp('abc', 'abd')                         ! -1
! print *, lexcmp('file2', 'file10')                    ! +1 (plain lexical)
! print *, lexcmp('file2', 'file10', natural=.true.)    ! -1
! print *, lexcmp('ABC', 'abc', nocase=.true.)          !  0


! **Portability notes**

! - **Source form:** use a ".f90" extension. If you need to force free form,
!   use "-free" (Intel Linux/macOS), "/free" (Intel Windows), 
! "-ffree-form" (gfortran and flang), or the matching Visual Studio 
! project setting.
! - **Standards check:** "gfortran -std=f95 -Wall" compiles it cleanly, 
! which is a good way to confirm you haven''t leaned on an extension.
! - **Collation:** "iachar" is deliberately used instead of the "ichar" 
! intrinsic or "LLT"/"LGT", so you get ASCII ordering everywhere, not 
! whatever the platform''s default character set provides. Don''t swap in 
! "ichar", since it isn''t guaranteed to be ASCII.
! - **Line endings:** if strings come from files written on Windows and 
! read on CentOS or OSX, a stray trailing "char(13)" will make 
! otherwise-equal strings differ. Strip it on input, for example with 
! "s = s(1:len_trim(s)-1)" when the last character is "achar(13)".
! - **Optional arguments in "pure" functions:** this is legal F95 and 
! works in all four compilers. If an older toolchain objects, drop 
! "pure" from the three procedures.

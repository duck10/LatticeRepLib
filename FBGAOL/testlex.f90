program testlex
  use lexorder_mod
  implicit none
  integer :: nfail
  nfail = 0

  call chk('abc < abd',            lexcmp('abc','abd'),                    -1)
  call chk('abc = abc',            lexcmp('abc','abc'),                     0)
  call chk('abd > abc',            lexcmp('abd','abc'),                     1)
  call chk('prefix sorts first',   lexcmp('abc','abcd'),                   -1)
  call chk('trailing blanks',      lexcmp('abc   ','abc'),                  0)
  call chk('empty vs empty',       lexcmp('',''),                           0)
  call chk('empty vs a',           lexcmp('','a'),                         -1)
  call chk('plain file2/file10',   lexcmp('file2','file10'),                1)
  call chk('natural file2/file10', lexcmp('file2','file10',natural=.true.),-1)
  call chk('natural x9/x10',       lexcmp('x9','x10',natural=.true.),      -1)
  call chk('natural leading 0s',   lexcmp('file002','file2',natural=.true.),0)
  call chk('upper < lower',        lexcmp('ABC','abc'),                    -1)
  call chk('nocase ABC/abc',       lexcmp('ABC','abc',nocase=.true.),       0)
  call chk('nat+nocase',           lexcmp('File2','file10',.true.,.true.), -1)

  if (nfail == 0) then
    print *, 'ALL TESTS PASSED'
  else
    print *, nfail, ' TEST(S) FAILED'
    stop 1
  end if

contains

  subroutine chk(label, got, expect)
    character(len=*), intent(in) :: label
    integer, intent(in) :: got, expect
    if (got /= expect) then
      print *, 'FAIL: ', label, ' got', got, ' expected', expect
      nfail = nfail + 1
    end if
  end subroutine chk

end program testlex


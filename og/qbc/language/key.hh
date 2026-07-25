//$TOKEN        KEY
//$STATEMENT    <OFF> +-1
//$NAME         B_StmtKEY_state($*)

    #warning "FIXME: KEY ON/OFF/LIST unimplemented"

//$TOKEN        KEY
//$STATEMENT    <ON> +1
//$NAME         B_StmtKEY_state($*)

    #warning "FIXME: KEY ON/OFF/LIST unimplemented"

//$TOKEN        KEY
//$STATEMENT    <LIST> +2
//$NAME         B_StmtKEY_state($*)

    #warning "FIXME: KEY ON/OFF/LIST unimplemented"

//$TOKEN        KEY
//$STATEMENT    N,S

    #warning "FIXME: KEY unimplemented"

//$TOKEN        KEY
//$STATEMENT    (N) <OFF> +-1
//$NAME         B_StmtKEYn_state($*)

    #warning "FIXME: KEY(N) ON/OFF/STOP unimplemented"

//$TOKEN        KEY
//$STATEMENT    (N) <ON> +1
//$NAME         B_StmtKEYn_state($*)

    #warning "FIXME: KEY(N) ON/OFF/STOP unimplemented"

//$TOKEN        KEY
//$STATEMENT    (N) <STOP> +0
//$NAME         B_StmtKEYn_state($*)

    #warning "FIXME: KEY(N) ON/OFF/STOP unimplemented"

//$TOKEN        ON KEY
//$STATEMENT    (N) <GOSUB> 0

    #warning "FIXME: ON KEY(N) unimplemented"

//$TOKEN        ON KEY
//$STATEMENT    (N) <GOSUB> L

    #warning "FIXME: ON KEY(N) unimplemented"

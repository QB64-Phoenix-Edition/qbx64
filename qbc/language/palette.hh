//$TOKEN        PALETTE
//$STATEMENT    N,N

    void B_StmtPALETTE(int index, int value)
    {
        CurScreen->SetPalette(index, value);
    }

//$TOKEN        PALETTE
//$STATEMENT    <USING> A

    template<typename Data>
    void B_StmtPALETTE_USING(Data& data)
    {
        #warning "FIXME: PALETTE USING is unimplemented"
        // FIXME: Allow an array index
    }

//$TOKEN        PALETTE
//$STATEMENT    

    void B_StmtPALETTE()
    {
        #warning "FIXME: PALETTE without params is unimplemented"
        // TODO: Restore default palette
    }

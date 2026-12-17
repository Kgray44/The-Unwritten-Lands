"""Isolated C7 two-port conservation tests. SI, no world or save access."""
from dataclasses import dataclass
import math
import unittest


@dataclass
class Store:
    volume: float
    capacity: float


@dataclass(frozen=True)
class Port:
    store: Store
    head: float  # total head on a common datum, supplied by the boundary solver
    pressurized: bool = False


def transfer(a, b, request, limit, dt, efficiency=0., loss=0., *, coupling=False):
    """Accept one signed request from an external rating. Passive links only.

    Call once per shared face in stable order. Return actual signed m3/s
    and maximum recoverable joules. Update heads before the next solve.
    """
    values=(a.head,b.head,request,limit,dt,efficiency,loss,
            a.store.volume,b.store.volume,a.store.capacity,b.store.capacity)
    if (not all(map(math.isfinite,values)) or a.store is b.store or dt<=0
            or not 0<=efficiency<=1 or min(loss,limit)<0
            or any(not 0<=s.volume<=s.capacity for s in (a.store,b.store))
            or (a.pressurized != b.pressurized and not coupling)):
        raise ValueError("Invalid port, units or unmodelled pressure transition")
    src,dst=(a,b) if request>=0 else (b,a)
    head=src.head-dst.head-loss
    if head<=0:
        return 0.,0.
    amount=min(min(abs(request),limit)*dt,src.store.volume,dst.store.capacity-dst.store.volume)
    energy=1000*9.80665*head*amount*efficiency
    rate=math.copysign(amount/dt,request)
    if not all(map(math.isfinite,(energy,rate))):
        raise ValueError("Boundary overflow")
    src.store.volume-=amount
    dst.store.volume+=amount
    return rate,energy


class Ports(unittest.TestCase):
    def test_generation_and_reverse(self):
        a,b=Port(Store(4,6),5),Port(Store(1,10),2)
        self.assertEqual(transfer(a,b,-2,2,1), (0.,0.))
        q,j=transfer(b,a,-2,1,.5,.8,.5)
        self.assertEqual(q,-1)
        self.assertAlmostEqual(j,9806.65)
        self.assertEqual((a.store.volume,b.store.volume),(3.5,1.5))

    def test_empty_full_sealed_and_head(self):
        for v,w,limit,h in [(0,0,3,2),(1,2,3,2),(1,0,0,2),(1,0,3,1)]:
            a,b=Port(Store(v,2),h),Port(Store(w,2),1)
            self.assertEqual(transfer(a,b,1,limit,1,1),(0.,0.))

    def test_two_claims_do_not_duplicate_water(self):
        a=Port(Store(1,2),2)
        b,c=Port(Store(.75,1),0),Port(Store(0,1),0)
        self.assertEqual(transfer(a,b,10,10,1),(.25,0.))
        self.assertEqual(transfer(a,c,10,10,1),(.75,0.))
        self.assertEqual(sum(x.store.volume for x in (a,b,c)),1.75)

    def test_guardrails(self):
        a,b=Port(Store(1,2),2,True),Port(Store(0,1),0)
        for other in (b,a,Port(Store(1,2),math.inf,True)):
            with self.assertRaises(ValueError):
                transfer(a,other,1,1,1)
        with self.assertRaises(ValueError):
            transfer(a,b,1,1,1,1.01,coupling=True)
        self.assertEqual(transfer(a,b,1,1,1,coupling=True),(1.,0.))


if __name__=="__main__":
    unittest.main()

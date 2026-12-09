#import "input_screen.hpp"
#import <GameController/GameController.h>
#include "port/input.hpp"
#include <algorithm>
#include <cmath>
using port::input::Action;

@interface InputPad : UIView
@property(nonatomic,copy) void (^changed)(CGPoint delta);
@property(nonatomic,copy) void (^ended)(void);
@property(nonatomic) BOOL joystick;
- (void)resetPad;
@end
@implementation InputPad {
    UITouch *_activeTouch;
    CGPoint _origin, _last, _knob;
}
- (instancetype)initWithFrame:(CGRect)frame {
    if((self=[super initWithFrame:frame])) {
        self.backgroundColor=UIColor.secondarySystemBackgroundColor;
        self.layer.cornerRadius=16;
        self.multipleTouchEnabled=NO;
        self.contentMode=UIViewContentModeRedraw;
    }
    return self;
}
- (void)drawRect:(CGRect)rect {
    (void)rect;
    NSString *label=self.joystick?@"MOVE":@"LOOK / SWIPE";
    [label drawAtPoint:CGPointMake(12,10) withAttributes:@{NSFontAttributeName:[UIFont boldSystemFontOfSize:13],NSForegroundColorAttributeName:UIColor.secondaryLabelColor}];
    if(self.joystick) {
        CGPoint c=CGPointMake(CGRectGetMidX(self.bounds),CGRectGetMidY(self.bounds)+8);
        CGFloat r=MIN(self.bounds.size.width,self.bounds.size.height)*0.28;
        [UIColor.tertiaryLabelColor setStroke];
        UIBezierPath *ring=[UIBezierPath bezierPathWithOvalInRect:CGRectMake(c.x-r,c.y-r,2*r,2*r)];
        ring.lineWidth=2;[ring stroke];
        [UIColor.systemBlueColor setFill];
        CGPoint p=CGPointMake(c.x+_knob.x*r,c.y+_knob.y*r);
        [[UIBezierPath bezierPathWithOvalInRect:CGRectMake(p.x-15,p.y-15,30,30)] fill];
    }
}
- (void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    (void)event;
    if(_activeTouch)return;
    _activeTouch=touches.anyObject;
    _origin=_last=[_activeTouch locationInView:self];
}
- (void)touchesMoved:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    (void)event;
    if(!_activeTouch||![touches containsObject:_activeTouch])return;
    CGPoint p=[_activeTouch locationInView:self];
    CGPoint delta=CGPointMake(p.x-_last.x,p.y-_last.y);
    if(self.joystick) {
        CGFloat radius=MAX(20,MIN(self.bounds.size.width,self.bounds.size.height)*0.28);
        delta=CGPointMake((p.x-_origin.x)/radius,(p.y-_origin.y)/radius);
        CGFloat l=std::hypot(delta.x,delta.y);
        if(l>1){delta.x/=l;delta.y/=l;}
        _knob=delta;[self setNeedsDisplay];
    }
    _last=p;
    if(self.changed)self.changed(delta);
}
- (void)resetPad {
    _activeTouch=nil;_knob=CGPointZero;[self setNeedsDisplay];
    if(self.ended)self.ended();
}
- (void)touchesEnded:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    (void)event;if(_activeTouch&&[touches containsObject:_activeTouch])[self resetPad];
}
- (void)touchesCancelled:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    (void)event;if(_activeTouch&&[touches containsObject:_activeTouch])[self resetPad];
}
@end

@interface InputScreen : UIViewController
@end
@implementation InputScreen {
    port::input::State _state;
    InputPad *_movePad, *_lookPad;
    UILabel *_readout;
    CADisplayLink *_ticker;
    GCController *_controller;
    double _yaw,_pitch;
    std::uint32_t _lastPressed,_lastReleased;
}
- (UIButton*)button:(NSString*)title action:(Action)action {
    UIButton *b=[UIButton buttonWithType:UIButtonTypeSystem];
    [b setTitle:title forState:UIControlStateNormal];
    b.tag=static_cast<NSInteger>(action);
    b.backgroundColor=UIColor.secondarySystemBackgroundColor;
    b.layer.cornerRadius=10;
    [b.heightAnchor constraintGreaterThanOrEqualToConstant:44].active=YES;
    [b addTarget:self action:@selector(actionDown:) forControlEvents:UIControlEventTouchDown];
    [b addTarget:self action:@selector(actionUp:) forControlEvents:UIControlEventTouchUpInside|UIControlEventTouchUpOutside|UIControlEventTouchCancel];
    return b;
}
- (void)actionDown:(UIButton*)b {_state.setTouchAction(static_cast<Action>(b.tag),true);}
- (void)actionUp:(UIButton*)b {_state.setTouchAction(static_cast<Action>(b.tag),false);}
- (void)loadView {
    self.view=[UIView new];self.view.backgroundColor=UIColor.systemBackgroundColor;
    self.view.multipleTouchEnabled=YES;
    UIButton *close=[UIButton buttonWithType:UIButtonTypeSystem];
    [close setTitle:@"Back to diagnostics" forState:UIControlStateNormal];
    [close addTarget:self action:@selector(closeScreen) forControlEvents:UIControlEventTouchUpInside];
    _readout=[UILabel new];_readout.numberOfLines=0;_readout.textAlignment=NSTextAlignmentCenter;
    _readout.font=[UIFont monospacedSystemFontOfSize:13 weight:UIFontWeightRegular];
    _movePad=[InputPad new];_movePad.joystick=YES;
    _lookPad=[InputPad new];
    __weak InputScreen *weakSelf=self;
    _movePad.changed=^(CGPoint p){InputScreen *s=weakSelf;if(s)s->_state.setTouchMove({float(p.x),float(-p.y)});};
    _movePad.ended=^{InputScreen *s=weakSelf;if(s)s->_state.setTouchMove({});};
    _lookPad.changed=^(CGPoint p){InputScreen *s=weakSelf;if(s)s->_state.addSwipe({float(p.x),float(p.y)});};
    UIStackView *pads=[[UIStackView alloc] initWithArrangedSubviews:@[_movePad,_lookPad]];
    pads.distribution=UIStackViewDistributionFillEqually;pads.spacing=10;
    [pads.heightAnchor constraintEqualToConstant:144].active=YES;
    UIStackView *r1=[[UIStackView alloc] initWithArrangedSubviews:@[[self button:@"Interact" action:Action::interact],[self button:@"Jump" action:Action::jump],[self button:@"Sprint" action:Action::sprint]]];
    UIStackView *r2=[[UIStackView alloc] initWithArrangedSubviews:@[[self button:@"Crouch" action:Action::crouch],[self button:@"Menu" action:Action::menu],[self button:@"Inventory" action:Action::inventory]]];
    for(UIStackView *r in @[r1,r2]){r.distribution=UIStackViewDistributionFillEqually;r.spacing=8;}
    UISlider *slider=[UISlider new];slider.minimumValue=0.25;slider.maximumValue=3;
    float stored=[NSUserDefaults.standardUserDefaults floatForKey:@"inputSensitivity"];
    _state.setSensitivity(stored>0?stored:1);slider.value=_state.sensitivity();
    slider.accessibilityLabel=@"Camera swipe sensitivity";
    [slider addTarget:self action:@selector(sensitivity:) forControlEvents:UIControlEventValueChanged];
    UILabel *label=[UILabel new];label.text=@"Camera sensitivity";label.textAlignment=NSTextAlignmentCenter;
    UIStackView *stack=[[UIStackView alloc] initWithArrangedSubviews:@[close,_readout,pads,r1,r2,label,slider]];
    stack.axis=UILayoutConstraintAxisVertical;stack.spacing=10;stack.translatesAutoresizingMaskIntoConstraints=NO;
    UIScrollView *scroll=[UIScrollView new];scroll.translatesAutoresizingMaskIntoConstraints=NO;
    scroll.delaysContentTouches=NO;scroll.canCancelContentTouches=NO;
    // Keep gestures on the pads and buttons independent; scroll outside controls.
    [self.view addSubview:scroll];[scroll addSubview:stack];
    UILayoutGuide *safe=self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [scroll.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [scroll.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor],
        [scroll.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [scroll.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],
        [stack.topAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.topAnchor constant:8],
        [stack.bottomAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.bottomAnchor constant:-8],
        [stack.leadingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.leadingAnchor constant:12],
        [stack.trailingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.trailingAnchor constant:-12],
        [stack.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor constant:-24]
    ]];
}
- (void)sensitivity:(UISlider*)slider {
    _state.setSensitivity(slider.value);
    [NSUserDefaults.standardUserDefaults setFloat:_state.sensitivity() forKey:@"inputSensitivity"];
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(onInactive:) name:UIApplicationWillResignActiveNotification object:nil];
    _ticker=[CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];
    [_ticker addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}
- (void)viewWillDisappear:(BOOL)animated {
    [super viewWillDisappear:animated];
    [_ticker invalidate];_ticker=nil;
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [self resetInputs];
}
- (void)onInactive:(NSNotification*)notification {(void)notification;[self resetInputs];}
- (void)resetInputs {
    [_movePad resetPad];[_lookPad resetPad];_state.resetAll();_controller=nil;
}
- (void)closeScreen {[self dismissViewControllerAnimated:YES completion:nil];}
- (void)tick:(CADisplayLink*)link {
    if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    GCController *selected=nil;
    for(GCController *c in GCController.controllers)if(c.extendedGamepad){selected=c;break;}
    if(selected!=_controller){_state.resetController();_controller=selected;}
    GCExtendedGamepad *g=_controller.extendedGamepad;
    if(g) {
        _state.setControllerMove({g.leftThumbstick.xAxis.value,g.leftThumbstick.yAxis.value});
        _state.setControllerLook({g.rightThumbstick.xAxis.value,g.rightThumbstick.yAxis.value});
        std::uint32_t mask=0;
        if(g.buttonA.pressed)mask|=2;
        if(g.buttonX.pressed)mask|=1;
        if(g.buttonB.pressed)mask|=8;
        if(g.leftShoulder.pressed)mask|=4;
        if(g.buttonMenu.pressed)mask|=16;
        if(g.buttonY.pressed)mask|=32;
        _state.setControllerActions(mask);
    }
    auto f=_state.consume();
    double dt=std::clamp(link.targetTimestamp-link.timestamp,0.0,0.1);
    _yaw=std::remainder(_yaw+f.cameraDelta.x*0.15+f.cameraStick.x*120*dt,360.0);
    _pitch=std::clamp(_pitch+f.cameraDelta.y*0.15-f.cameraStick.y*120*dt,-89.0,89.0);
    if(f.pressed)_lastPressed=f.pressed;if(f.released)_lastReleased=f.released;
    _readout.text=[NSString stringWithFormat:@"INPUT TEST — no game\nMove: %.2f / %.2f\nCamera: %.1f° / %.1f°\nHeld: %02X  Press: %02X  Release: %02X\nController: %@",f.move.x,f.move.y,_yaw,_pitch,(unsigned)f.held,(unsigned)_lastPressed,(unsigned)_lastReleased,_controller?(_controller.vendorName ?: @"Connected"):@"None"];
}
@end
UIViewController *MakeInputScreen(void) {
    InputScreen *vc=[InputScreen new];vc.modalPresentationStyle=UIModalPresentationFullScreen;return vc;
}
